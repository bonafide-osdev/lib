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

// (an invalid thread when there is no such mount point)
thread_num get_mp_driver_from_MP(user_mp_t *MP){
	if (MP == NULL || !MP->valid) {
		thread_num none = { INVALID_PID, INVALID_TID };
		return none;
	}
	MP->dname[sizeof(MP->dname) - 1] = '\0';
	return find_ipc_name(MP->dname);
}

thread_num get_mp_driver(const char *mp_name, thread_num req){
	user_mp_t *MP = get_mp(mp_name,req);
	thread_num driver = get_mp_driver_from_MP(MP);
	free(MP);
	return driver;
}
