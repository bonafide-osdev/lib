#ifndef _AUTH_H
#define _AUTH_H

#include "types.h"

#define AUTH_base (0x800)
#define AUTH_MP_get (AUTH_base + 0x10)

typedef struct auth_mp_request_s {
	thread_num process;
	char mount[64];
} auth_mp_request_t;

typedef struct user_mp_s {
	u32 device; // device | partition
	u32 path_length; // length of the path
	u32 permissions; // CHANGE | WRITE | READ
	bool valid; // is it valid (did the MP even exist ?) ?
	char dname[16]; // IPC name of driver
	char path[]; // rest of the path on the device/partition
} user_mp_t;

thread_num get_auth(void);
user_mp_t *get_mp(const char *mp_name,thread_num req); // returns the associated MP for the process/mountname
thread_num get_mp_driver_from_MP(user_mp_t *MP); // returns a usable thread_num for the MP
thread_num get_mp_driver(const char *mp_name, thread_num req); // returns just the thread_num for the driver

#endif	/*	_AUTH_H	*/
