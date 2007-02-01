#ifndef _AUTH_H
#define _AUTH_H

#include "sys/types.h"
#include "sys/cap.h"

#define AUTH_AUTH_USER 0xAA0
#define AUTH_ADD_SERV 0xAA5

typedef struct user_s {
	u64 uid;
} user_t;

// What auth is sent
typedef struct auth_s {
	u32 type;
	u16 data_length;
	char data[] __attribute__((aligned(4)));
} auth_packet;

// (AUTH_ADD_SERV) a program. The cap to talk to it with is sent with the message.
// auth sends it on to the program, which can talk to auth from then on
typedef struct auth_add_s {
	cap_id cap; // (auth fills it in)
	u8 nlength;
	char name[]; // (ended by a 0, which nlength leaves out)
} auth_add_service;

// (AUTH_AUTH_USER) is this really that user ? auth sends it back, with the answer
typedef struct user_auth_s {
	char name[32]; // (these are ended by a 0)
	char secret[64];
	bool success;
} user_auth_t;

typedef struct user_mp_s {
	u32 device; // device | partition
	u32 permissions; // CHANGE | WRITE | READ
	bool valid; // is it valid (did the MP even exist ?) ?
	char dname[32]; // global name for the device, from devmgr
	int path_length; // how long is the rest of the path
	char path[]; // rest of the path on the device/partition
} user_mp_t;

// (in libauth)
bool user_compare(user_t u1, user_t u2); // are they the same user?

#endif	/*	_AUTH_H	*/
