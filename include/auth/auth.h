#ifndef _AUTH_H
#define _AUTH_H

#include "os/types.h"
#include "os/cap.h"

#define AUTH_ADD_SERV 0x1000

// What auth is sent. The packets can come one after the other, so the size of
// the data is a multiple of 4 (AUTH_ROUND)
#define AUTH_ROUND(X) (((X) + 3) & ~3)
typedef struct auth_s {
	u32 type;
	u16 data_length;
	char data[] __attribute__((aligned(4)));
} auth_packet;

// (AUTH_ADD_SERV) a program, and the cap to talk to it with
typedef struct auth_add_s {
	cap_id cap;
	u8 nlength;
	char name[]; // (ended by a 0, which nlength leaves out)
} auth_add_service;

typedef struct user_mp_s {
	u32 device; // device | partition
	u32 permissions; // CHANGE | WRITE | READ
	bool valid; // is it valid (did the MP even exist ?) ?
	char dname[32]; // global name for the device, from devmgr
	int path_length; // how long is the rest of the path
	char path[]; // rest of the path on the device/partition
} user_mp_t;

#endif	/*	_AUTH_H	*/
