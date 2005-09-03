#include <types.h>
#include <string.h>
#include <os.h>
#include <malloc.h>
#include <locks.h>
#include <auth.h>

static pid_t auth_pid = INVALID_PID;
static lock auth_ipc_lock = initial_lock;
pid_t get_auth(void) {
	return find_ipc_threadsafe("AUTH", &auth_ipc_lock, &auth_pid);
}

// Asks AUTH where the mount point is for process req (NULL if out of memory;
// the caller frees the answer)
user_mp_t *get_mp(const char *mp_name,pid_t req){
	auth_mp_request_t mp_req;
	user_mp_t *u_mp = (user_mp_t *)malloc(sizeof(user_mp_t));
	if (u_mp == NULL)
		return NULL;
	mp_req.process = req;
	strncpy(mp_req.mount,mp_name,sizeof(mp_req.mount));
	mp_req.mount[sizeof(mp_req.mount) - 1] = '\0';
	u_mp->valid = false; // (in case there's no answer)
	struct ipc_mesg ipc_out = { .to = get_auth(), .message = AUTH_MP_get,
		.copy_data = &mp_req, .copy_length = sizeof(mp_req) };
	struct ipc_mesg ipc_in = { .copy_data = u_mp, .copy_length = sizeof(user_mp_t) };
	send_ipc(&ipc_out,&ipc_in);
	return u_mp;
}

auth_token_t *get_auth_token(int purpose)
{
	auth_token_t *token = (auth_token_t *)malloc(sizeof(auth_token_t));
	if (token == NULL)
		return NULL;
	
	struct ipc_mesg ipc_out = { .to = get_auth(), .message = AUTH_TOKEN_create,
		.copy_data = &purpose, .copy_length = sizeof(purpose) };
	struct ipc_mesg ipc_in = { .copy_data = token, .copy_length = sizeof(auth_token_t) };
	send_ipc(&ipc_out,&ipc_in);
	
	if(ipc_in.message == AUTH_TOKEN_create)
		return token;
	free(token);
	return NULL;
}

int use_auth_token(auth_token_t *token)
{
	int buf = -1; // (what AUTH answers: svn returned the message's code)
	
	struct ipc_mesg ipc_out = { .to = get_auth(), .message = AUTH_TOKEN_use,
		.copy_data = token, .copy_length = sizeof(auth_token_t) };
	struct ipc_mesg ipc_in = { .copy_data = &buf, .copy_length = sizeof(buf) };
	send_ipc(&ipc_out,&ipc_in);
	
	return buf;
}

// The name of the user process pid runs as, or NULL when AUTH knows of none
// (the caller frees it)
char *get_user_pid(pid_t pid)
{
	char *uname = malloc(80);
	if (uname == NULL)
		return NULL;
	uname[0] = '\0';
	struct ipc_mesg ipc_out = { .to = get_auth(), .message = AUTH_GET_owner,
		.copy_data = &pid, .copy_length = sizeof(pid) };
	struct ipc_mesg ipc_in = { .copy_data = uname, .copy_length = 80 };
	send_ipc(&ipc_out,&ipc_in);
	uname[79] = '\0';
	if(ipc_in.message != AUTH_RET_owner || uname[0] == '\0'){
		free(uname);
		return NULL;
	}
	return uname;
}
