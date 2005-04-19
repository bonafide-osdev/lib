#ifndef _AUTH_H
#define _AUTH_H

#include "types.h"
#include "os.h"
#include "malloc.h"

#define AUTH_base (0x800)
#define AUTH_GET_owner (AUTH_base + 0x01)
#define AUTH_RET_owner (AUTH_base + 0x02)

#define AUTH_MP_get (AUTH_base + 0x10)
#define AUTH_TOKEN_create (AUTH_base + 0x11)
#define AUTH_TOKEN_use (AUTH_base + 0x12)

typedef struct auth_mp_request_s {
	thread_num process;
	char mount[64];
} auth_mp_request_t;

typedef struct user_mp_s {
	u32 device; // device | partition
	u32 permissions; // CHANGE | WRITE | READ
	bool valid; // is it valid (did the MP even exist ?) ?
	char dname[16]; // IPC name of driver
	char path[3072]; // rest of the path on the device/partition
} user_mp_t;

thread_num get_auth(void);
user_mp_t *get_mp(const char *mp_name,thread_num req); // returns the associated MP for the process/mountname
// returns a usable thread_num for the MP (an invalid one when there is no such mount point)
static inline thread_num get_mp_driver_from_MP(user_mp_t *MP){
	if (MP == NULL || !MP->valid) {
		thread_num none = { INVALID_PID, INVALID_TID };
		return none;
	}
	MP->dname[sizeof(MP->dname) - 1] = '\0';
	return find_ipc_name(MP->dname);
}

// returns just the thread_num for the driver
static inline thread_num get_mp_driver(const char *mp_name, thread_num req){
	user_mp_t *MP = get_mp(mp_name,req);
	thread_num driver = get_mp_driver_from_MP(MP);
	free(MP);
	return driver;
}


/****************************************************/
/* token stuff */
typedef struct auth_token_s {
	u32 tid;	/* Token ID */
	u32 rand;	/* Our random "key" */
	u32 uhash;	/* Hash of the username (oneway) */
	u32 purpose;
} auth_token_t;

auth_token_t *get_auth_token(int purpose);
int use_auth_token(auth_token_t *token);
char *get_user_pid(thread_num tn);

/* Purposes */
#define AUTH_TOKEN_GET_PRIVS 1	/* switch to another user's privilige temporarily for creating processes on behalf of that user */

#endif	/*	_AUTH_H	*/
