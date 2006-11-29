#ifndef _DEVMGR_H
#define _DEVMGR_H

#include "os/types.h"

#define DEVMGR_ADD_DRIVER 0xDAD
#define DEVMGR_ADD_BUS 0xDAB

// What devmgr is sent
typedef struct devmgr_s {
	u32 type;
	u16 data_length;
	char data[] __attribute__((aligned(4)));
} devmgr_packet;

// (DEVMGR_ADD_DRIVER) a driver. The cap to talk to it with is sent with the
// message. devmgr sends it on to the driver, which can then talk to devmgr
typedef struct devmgr_dad_s {
	int driver; // how long its name is
	char name[]; // (ended by a 0, which driver leaves out)
} devmgr_add_driver;

// (DEVMGR_ADD_BUS) the driver that sends it is for a bus. devmgr sends it back
// with the driver's id
typedef struct devmgr_dab_s {
	char name[16]; // bus name (ended by a 0)
	u32 id; // from devmgr, the id it gave the driver (0: it couldn't add it)
} devmgr_add_bus;

#endif	/*	_DEVMGR_H */
