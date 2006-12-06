#ifndef _DEVMGR_H
#define _DEVMGR_H

#include "os/types.h"

#define DEVMGR_ADD_DRIVER 0xDAD
#define DEVMGR_ADD_BUS 0xDAB
#define DEVMGR_BUS_ADD_DEVICE 0xDBAD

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
// with their ids
typedef struct devmgr_dab_s {
	char name[16]; // bus name (ended by a 0)
	u32 id; // from devmgr, the id it gave the bus
	u32 id2; // and the driver's (0: it couldn't add it)
} devmgr_add_bus;

#define DEVICE_CONNECTED 0x1
#define DEVICE_ACTIVE 0x2 // (not powered down, suspended, etc)

// (DEVMGR_BUS_ADD_DEVICE) a bus's driver has found a device. devmgr sends it back
// with the device's id
typedef struct devmgr_dbad_s {
	u32 id; // bus's id for this device
	u32 busid; // devmgr id for the bus driver
	u32 status; // DEVICE_CONNECTED | DEVICE_ACTIVE. From devmgr, the id it gave the
	            // device (0: it couldn't add it)
} devmgr_bus_add_device;

#endif	/*	_DEVMGR_H */
