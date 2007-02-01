#ifndef _DEVMGR_H
#define _DEVMGR_H

#include "sys/types.h"

#define DEVMGR_ADD_DRIVER 0xDAD
#define DEVMGR_ADD_BUS 0xDAB
#define DEVMGR_BUS_ADD_DEVICE 0xDBAD
#define DEVMGR_BUS_GET_INFO 0xDB61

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

// What can be asked about a device
typedef enum { devmgr_none, devmgr_io, devmgr_irq, devmgr_mem, devmgr_vendev, devmgr_cust } devmgr_info_type;

typedef struct devmgr_dbgip_s {
	u64 start; // the start of what was asked for (devmgr_vendev: the vendor's id)
	u64 length; // how long it is (devmgr_vendev: the device's id)
	u64 extra; // anything extra that should be known
} devmgr_bus_get_info_part;

// (DEVMGR_BUS_GET_INFO) devmgr asks a bus's driver about a device, and it sends
// this back, with the answer
typedef struct devmgr_dbgi_s {
	u32 id; // bus's id for the device. From the bus, devmgr's id for it
	devmgr_info_type dit; // what's asked for
	u32 len; // how many parts the answer has
	devmgr_bus_get_info_part info[];
} devmgr_bus_get_info;

#endif	/*	_DEVMGR_H */
