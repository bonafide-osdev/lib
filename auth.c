#include <types.h>
#include <string.h>
#include <os.h>
#include <malloc.h>
#include <locks.h>
#include <auth.h>

static thread_num auth_tn = { INVALID_PID, INVALID_TID };
static lock auth_ipc_lock = initial_lock;
thread_num get_auth(void) {
	return find_ipc_threadsafe("AUTH", &auth_ipc_lock, &auth_tn);
}

// Asks AUTH where the mount point is for process req (NULL if out of memory;
// the caller frees the answer)
user_mp_t *get_mp(const char *mp_name,thread_num req){
	u32 code;
	auth_mp_request_t mp_req;
	user_mp_t *u_mp = (user_mp_t *)malloc(sizeof(user_mp_t)+1024);
	if (u_mp == NULL)
		return NULL;
	mp_req.process = req;
	strncpy(mp_req.mount,mp_name,sizeof(mp_req.mount));
	mp_req.mount[sizeof(mp_req.mount) - 1] = '\0';
	send_ipc(get_auth(),AUTH_MP_get,&mp_req,sizeof(mp_req),NULL,0);
	receive_ipc_from(get_auth(),&code,u_mp,(sizeof(user_mp_t)+1024),NULL,0);
	return u_mp;
}

auth_token_t *get_auth_token(int purpose)
{
	u32 code;
	auth_token_t *token = (auth_token_t *)malloc(sizeof(auth_token_t));
	if (token == NULL)
		return NULL;
	
	send_ipc(get_auth(), AUTH_TOKEN_create, &purpose, sizeof(purpose), NULL,0);
	receive_ipc_from(get_auth(),&code, token, sizeof(auth_token_t), NULL,0);
	
	if(code == AUTH_TOKEN_create)
		return token;
	free(token);
	return NULL;
}

int use_auth_token(auth_token_t *token)
{
	u32 code;
	int buf = -1;
	
	send_ipc(get_auth(), AUTH_TOKEN_use, token, sizeof(auth_token_t), NULL,0);
	receive_ipc_from(get_auth(),&code, &buf,sizeof(buf), NULL,0);
	
	return buf;
}

// The name of the user tn's process runs as, or NULL when AUTH knows of none
// (the caller frees it)
char *get_user_pid(thread_num tn)
{
	u32 code;
	char *uname = malloc(80);
	if (uname == NULL)
		return NULL;
	uname[0] = '\0';
	send_ipc(get_auth(),AUTH_GET_owner, &tn , sizeof(thread_num) , NULL , 0);
	receive_ipc_from(get_auth(),&code, uname, 80, NULL, 0);
	uname[79] = '\0';
	if(code != AUTH_RET_owner || uname[0] == '\0'){
		free(uname);
		return NULL;
	}
	return uname;
}
