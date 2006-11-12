#ifndef _DEVMGR_H
#define _DEVMGR_H

#include "os/types.h"

#define DEVMGR_ADD_DRIVER 0xDAD

// What devmgr is sent
typedef struct devmgr_s {
	u32 type;
	u16 data_length;
	char data[] __attribute__((aligned(4)));
} devmgr_packet;

// (DEVMGR_ADD_DRIVER) a driver. The cap to talk to it with is sent with the message
typedef struct devmgr_add_s {
	int driver; // how long its name is
	char name[]; // (ended by a 0, which driver leaves out)
} devmgr_add_driver;

#endif	/*	_DEVMGR_H */
