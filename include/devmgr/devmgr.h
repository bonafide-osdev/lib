#ifndef _DEVMGR_H
#define _DEVMGR_H

#include "sys/types.h"
#include "sys/cap.h"

#define DEVMGR_ADD_DRIVER 0xDAD
#define DEVMGR_ADD_BUS 0xDAB
#define DEVMGR_BUS_ADD_DEVICE 0xDBAD
#define DEVMGR_BUS_GET_INFO 0xDB61
#define DEVMGR_DRIVER_SET_INFO 0xDD51
#define DEVMGR_DRIVER_FIND_DEVICE 0xDDFD
#define DEVMGR_DRIVER_FIND_CLASS 0xDDFC
#define DEVMGR_DEVICE_GET_INFO 0xDD61
#define DEVMGR_DRIVER_ADD_DEVICE 0xDDAD
#define DEVMGR_ADD_ENGINE 0xDAE
#define DEVMGR_DRIVER_ENGINE_CONNECT 0xDDEC
#define DEVMGR_ENGINE_FIND_CLASS 0xDEFC
#define DEVMGR_DRIVER_OVER 0xDD0E
#define DEVMGR_DRIVER_LOST 0xDD15
#define DEVMGR_DRIVER_ABOUT 0xDDAB
#define DEVMGR_DRIVER_RESTART 0xDD5A
#define DEVMGR_BUS_REMOVE_DEVICE 0xDB6D
#define DEVMGR_BUS_CONNECT 0xDBC0
#define DEVMGR_DEVICE_CONNECT 0xDDC0
#define DEVMGR_DEVICE_GONE 0xDD60
#define DEVMGR_DEVICE_RESET 0xDDE5

// What every packet that devmgr is sent (or sends) starts with. (devmgr_mesgs.d
// in devmgr has all of these too, for D)
typedef struct devmgr_s {
	u32 type;
	u32 data_length; // how much there is after this header
} devmgr_packet;

// (DEVMGR_ADD_DRIVER) a driver. The cap to talk to it with is sent with the
// message. devmgr sends it on to the driver with the driver's id, and the driver
// can talk to devmgr from then on
typedef struct devmgr_dad_s {
	devmgr_packet header;
	u32 id; // from devmgr
	char name[24]; // (ended by a 0)
} devmgr_add_driver;

// Which bus it's about
typedef struct devmgr_dbi_s {
	u32 DMB; // devmgr's id for the bus
	u32 DMD; // devmgr's id for the bus's driver
	u32 D; // the driver's id for the bus
} devmgr_bus_ids;

// (DEVMGR_ADD_BUS) the driver that sends it has a bus. devmgr sends it back with
// the bus's id
typedef struct devmgr_dab_s {
	devmgr_packet header;
	char name[16]; // bus name (ended by a 0)
	devmgr_bus_ids id;
} devmgr_add_bus;

#define DEVICE_CONNECTED 0x1
#define DEVICE_ACTIVE 0x2 // (not powered down, suspended, etc)

// (DEVMGR_BUS_ADD_DEVICE) a bus's driver has found a device. devmgr sends it back
// with the device's id
typedef struct devmgr_dbad_s {
	devmgr_packet header;
	devmgr_bus_ids id;
	u32 DMid; // devmgr's id for the device
	u32 Did; // the driver's id for it
	u32 status; // DEVICE_CONNECTED | DEVICE_ACTIVE
} devmgr_bus_add_device;

// (DEVMGR_BUS_REMOVE_DEVICE) a device isn't there any more, on a bus where they can come and go. If the same one's
// back, that's a new device. There's no answer
typedef struct devmgr_dbrd_s {
	devmgr_packet header;
	devmgr_bus_ids id;
	u32 Did; // the driver's id for it. DEVMGR_REST: every one that was there before the bus's driver was started again,
	         // and hasn't been found since
} devmgr_bus_remove_device;
#define DEVMGR_REST 0xFFFFFFFF

// (DEVMGR_BUS_CONNECT) a device's driver wants to talk to its bus's driver, about only that device. (There isn't an
// answer: closing the cap is a no.) It's for buses whose devices can't be used without them, such as USB
typedef struct devmgr_dbc_s {
	devmgr_packet header;
	devmgr_bus_ids id;
	u32 Did; // the driver's id for the device
	cap_id cap; // to talk to its driver with
} devmgr_bus_connect;

// What can be asked about a device
typedef enum { devmgr_none, devmgr_io, devmgr_irq, devmgr_mem, devmgr_vendev, devmgr_cust, devmgr_class,
	devmgr_off // (only devmgr asks this) its driver has ended, so it has to stop: once this is answered, it can't use
	           // the system's memory, or its interrupt, until a driver asks where its ports or memory are.
	           // (start isn't 0 if it could still finish something then, so it has to be reset first)
} devmgr_info_type;

// devmgr_irq's answer is 0 if it hasn't got one that can be waited for. A driver says which it can use (in extra):
#define DEVMGR_IRQ_WIRE 0 // it can be shared, and lasts until the device has been dealt with
#define DEVMGR_IRQ_MESSAGE 1 // or if the device can, one of its own (from MESSAGE_IRQ on), which only comes once. A PCI
                             // device with MSI-X uses the first in its table

// What sort of device one is, as its bus says it: devmgr_class's answer (in start). PCI and USB both have these
// three numbers (USB calls the last one the protocol), but they don't mean the same things
#define DEVMGR_CLASS(class, subclass, interface) (((u32)(class) << 16) | ((u32)(subclass) << 8) | (u32)(interface))
// Which parts of that have to be the same
#define DEVMGR_CLASS_ALL 0xFFFFFF
#define DEVMGR_CLASS_SUBCLASS 0xFFFF00 // (whatever its interface is)

typedef struct devmgr_dbgip_s {
	u64 start; // the start of what was asked for (devmgr_vendev: the vendor's id, devmgr_irq: which one)
	u64 length; // how long it is (devmgr_vendev: the device's id)
	u64 extra; // anything extra that should be known
} devmgr_bus_get_info_part;

// (DEVMGR_BUS_GET_INFO) devmgr asks a bus's driver about a device, and it sends
// this back, with the answer
typedef struct devmgr_dbgi_s {
	devmgr_packet header;
	devmgr_bus_ids id;
	u32 DMid; // devmgr's id for the device
	u32 Did; // the driver's id for it
	devmgr_info_type dit; // what's asked for
	devmgr_bus_get_info_part info; // (the answer)
} devmgr_bus_get_info;

// Which driver it's about
typedef struct devmgr_ddi_s {
	u32 DMD; // devmgr's id for the driver
} devmgr_driver_ids;

// (DEVMGR_DRIVER_SET_INFO) a driver says what it's called, and which class of
// devices it's for. (These names are ended by a 0)
typedef struct devmgr_ddsi_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	bool subclass; // is it for only a part of the class ?
	char classname[16];
	char subclassname[16]; // (which part, if it is)
	char name[16];
} devmgr_driver_set_info;

// (DEVMGR_DRIVER_FIND_DEVICE) a driver says which device it can drive. devmgr sends
// this back for each one that there is, now or later, with an id for it: nothing else
// has that device
typedef struct devmgr_ddfd_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	u32 vend; // the vendor's id
	u32 dev; // and the vendor's id for the device
	u32 Did; // the id that this driver has for the device (from devmgr)
} devmgr_driver_find_device;

// (DEVMGR_DRIVER_FIND_CLASS) a driver can drive all devices of this sort on this sort of bus. devmgr sends
// a devmgr_driver_find_device for each. (Those that another driver knows the ids of are for that one, if it's
// here first)
typedef struct devmgr_ddfc_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	char bus[16]; // the bus's name (ended by a 0)
	u32 sort; // (see DEVMGR_CLASS)
	u32 mask; // which bits of it have to be the same
} devmgr_driver_find_class;

// (DEVMGR_DEVICE_GET_INFO) a driver asks something about one of its devices, and
// devmgr sends this back, with the answer
typedef struct devmgr_ddgi_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	u32 Did; // (as in devmgr_driver_find_device)
	devmgr_info_type dit; // what's asked for
	u32 pad; // (so it's the same for x86 and AMD64)
	devmgr_bus_get_info_part info; // (the answer. devmgr_cust: extra says which part)
} devmgr_device_get_info;

// (DEVMGR_DEVICE_CONNECT) a driver wants to talk to the driver of the bus that one of its devices is on. devmgr sends
// it back with a cap for that: once there is one, if that's being started again. (If that driver ends, the cap's dead.
// Then ask again: it's either that, or a DEVMGR_DEVICE_GONE)
typedef struct devmgr_ddc_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	u32 Did; // (as in devmgr_driver_find_device)
} devmgr_device_connect;

// (DEVMGR_DEVICE_GONE) devmgr tells a driver that one of its devices has been unplugged. That id isn't used again
typedef devmgr_device_connect devmgr_device_gone;

// (DEVMGR_DRIVER_ADD_DEVICE) a driver has a device that isn't on a bus. devmgr sends
// it back with the device's id
typedef struct devmgr_ddad_s {
	devmgr_packet header;
	devmgr_driver_ids id;
	u32 DMid; // devmgr's id for the device
	u32 Did; // the driver's id for it
} devmgr_driver_add_device;

// (DEVMGR_ADD_ENGINE) what devmgr says first to an engine: a program that uses
// drivers, which got its cap for devmgr from auth
typedef struct devmgr_dae_s {
	devmgr_packet header;
	u32 id; // from devmgr
} devmgr_add_engine;

// (DEVMGR_ENGINE_FIND_CLASS) an engine wants a driver for this class (or subclass).
// devmgr sends it back with a cap to talk to the driver with. If there isn't one that
// no engine has, that's without a cap, or (if it says to wait) once there is one
typedef struct devmgr_defc_s {
	devmgr_packet header;
	u32 id; // the engine's
	u32 wait;
	char classname[16]; // (ended by a 0)
	u32 driver; // (the answer) devmgr's id for the driver. One that has crashed and been started again has the same
	            // one, but another cap
} devmgr_find_class;

// (DEVMGR_DRIVER_LOST) an engine's driver has ended, and won't be started again. (If it could be, the engine only
// finds out that its cap is dead, and that comes first)
typedef struct devmgr_ddl_s {
	devmgr_packet header;
	u32 driver;
} devmgr_driver_lost;

// (DEVMGR_DRIVER_OVER) devmgr tells loader what to do with one of the drivers that it started. Loader answers the last
// with a DEVMGR_ADD_DRIVER, or with this if it can't
typedef enum {
	devmgr_over_end = 1, // end it, if it hasn't
	devmgr_over_forget, // it's ended, and its devices are off. (They could still write to its memory, so that's kept)
	devmgr_over_again, // the same, and then start it again
	devmgr_over_unused // its devices have been reset since the ones that have ended: so anything can use their memory
} devmgr_over;
typedef struct devmgr_ddo_s {
	devmgr_packet header;
	u32 what; // devmgr_over
	char name[24]; // (as in devmgr_add_driver)
} devmgr_driver_over;

typedef enum {
	devmgr_driver_none, // there isn't one
	devmgr_driver_running,
	devmgr_driver_starting, // it has ended, and will be back
	devmgr_driver_ended, // it had nothing to do
	devmgr_driver_failed // it kept crashing
} devmgr_driver_state;

// (DEVMGR_DRIVER_ABOUT) a program asks about a driver, and devmgr sends this back with the rest of it
typedef struct devmgr_dda_s {
	devmgr_packet header;
	u32 id; // which one: they're from 1
	u32 state; // devmgr_driver_state
	u32 devices; // how many it has
	u32 restarts; // how many times it has been started again
	char file[24]; // what loader calls it (these are ended by a 0)
	char name[16]; // what it calls itself
	char classname[16];
} devmgr_driver_about;

// (DEVMGR_DRIVER_RESTART) end a driver, and start it again. (Or only start it, if it had ended.) The user needs
// AUTH_RIGHT_DRIVERS. devmgr sends it back, with what happened
typedef enum { devmgr_restart_ok = 1, devmgr_restart_no_driver, devmgr_restart_not_allowed } devmgr_restart_status;
typedef struct devmgr_ddr_s {
	devmgr_packet header;
	u32 status;
	char name[24]; // the file, without its .bin, or what it calls itself. (Ended by a 0)
} devmgr_driver_restart;

// (DEVMGR_DRIVER_ENGINE_CONNECT) devmgr tells a driver that an engine has it now
typedef struct devmgr_ddec_s {
	devmgr_packet header;
	cap_id cap; // to talk to the engine with
} devmgr_driver_engine_connect;

// These are in libdevmgr, for drivers. (All of what these ask for comes later, in a
// message from devmgr)
// Say which driver this is, and wait for devmgr to say hello. This has to be first.
// (subclass can be NULL, if it's for all of the class)
bool devmgr_driv_init(const char *name, const char *subclass, const char *class);
// The cap that devmgr's messages come from
cap_id devmgr_get_cap(void);
// Ask for all of the devices of this sort
bool devmgr_driv_find_devices(u32 vend, u32 dev);
// Ask for all of those that are this sort, on this sort of bus ("PCI"), whoever made them:
// such as DEVMGR_CLASS(1, 6, 1) and DEVMGR_CLASS_ALL. They come in the same way
bool devmgr_driv_find_class(const char *bus, u32 sort, u32 mask);
// Ask something about a device (dev is our id for it). extra says which part, for
// devmgr_cust
bool devmgr_dev_get_info(u32 dev, devmgr_info_type dit, u32 extra);
// Ask for a cap to talk to the driver of the bus that it's on. It comes with a DEVMGR_DEVICE_CONNECT
bool devmgr_dev_connect(u32 dev);
// Say that it's been reset, so it won't finish anything that it was doing for a driver that has ended. Until then
// nothing else gets that driver's memory. Each driver whose device uses memory has to say this when it starts
bool devmgr_dev_was_reset(u32 dev);
// There's a device that isn't on a bus, so nothing else could find it (Did is our id
// for it). This waits for devmgr's id for it, and returns that (0: it didn't work).
// (A message about something else is lost: so do this before asking for anything)
u32 devmgr_dev_add_nonPnP(u32 Did);
// We have a bus (D is our id for it). This waits for devmgr's id, and bus gets what
// the bus's packets need. (A message about something else is lost: so make the
// buses before asking for anything)
bool devmgr_bus_make(const char *name, u32 D, devmgr_bus_ids *bus);
// There's a device on it (Did is our id for that)
bool devmgr_bus_new_device(const devmgr_bus_ids *bus, u32 Did, u32 status);
// It's not there any more. (Or DEVMGR_REST)
bool devmgr_bus_device_gone(const devmgr_bus_ids *bus, u32 Did);

// And these are for engines.
// Wait for devmgr to say hello. (cap is from auth_get_service("devmgr"))
bool devmgr_init(cap_id cap);
// Get a cap to talk to a driver for this class (or subclass) with. It's 0 if there
// isn't one that no engine has
cap_id devmgr_find_by_class(const char *classname);
// The same, but it doesn't wait: a DEVMGR_ENGINE_FIND_CLASS comes from devmgr with the
// cap, once there's a driver. (It's for one: ask again for another)
bool devmgr_want_class(const char *classname);
// An engine that has something to keep for a driver that's started again can remember which each cap is for, from the
// answers' ids. (devmgr_driver_id: 0 if it isn't one of those)
bool devmgr_remember_driver(cap_id cap, u32 driver);
u32 devmgr_driver_id(cap_id cap);
void devmgr_forget_driver(cap_id cap); // (its cap is dead)
// These are for programs that aren't waiting for a driver, as they wait for the answers.
// Get what about->id is. false: there isn't one, or devmgr's gone
bool devmgr_ask_driver(devmgr_driver_about *about);
devmgr_restart_status devmgr_restart(const char *name);

#endif	/*	_DEVMGR_H */
