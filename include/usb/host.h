//              ---- host.h ----
// this source code (making up part of the USB interface)
// is copyright 2027 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// libusbhost: what drivers for the older USB controllers have in common. It finds devices, tells devmgr about them,
// deals with hubs, and takes transfers from devices' drivers (see usb/usb.h). The controller's driver only has to move
// the data, and look after its own ports: it says how in a usbhost_driver.
//
// Each controller has a lock, for everything here. The driver's functions are all called with it, but for start. Two
// threads call them: one for the interrupts, and a worker, which does all that has to wait for something

#ifndef _USB_HOST_H
#define _USB_HOST_H

#include <pthread.h>
#include "sys/types.h"
#include "sys/cap.h"
#include "devmgr/devmgr.h"
#include "usb/usb.h"

#define USBHOST_PAGE 4096
#define USBHOST_ADDRESSES 128 // (0 is for one that hasn't been given its own yet)
#define USBHOST_INTERFACES 16
#define USBHOST_SECOND 100 // (what usbhost_now counts in)

// Memory that the controller uses too: some pages, all together, that don't go past a multiple of 64 KB
typedef struct usbhost_memory_s {
	void *at;
	u32 physical;
	u32 pages;
} usbhost_memory;

struct usbhost_device_s;
struct usbhost_controller_s;

typedef enum {
	usbhost_ready,
	usbhost_running, // the controller has a transfer
	usbhost_broken, // that went wrong, and the worker has to make the endpoint work again
	usbhost_late // it's taken too long (or nobody wants it now), so the worker has to stop it
} usbhost_state;

// One of a device's endpoints. It does one transfer at a time
typedef struct usbhost_endpoint_s {
	// What the controller's driver needs
	bool exists;
	u8 address;
	u8 type; // usb_endpoint_type
	u8 at_once; // how many packets it can have in each 125 us (interrupt endpoints of fast devices: 1 to 3)
	u16 packet; // the most that's in each
	u32 interval; // how often to ask it, in ms (interrupt endpoints)
	u32 max; // the most that a transfer can have. (open can make it less)
	bool toggle; // the next packet's (not for endpoint 0). The driver keeps this right, whatever happens
	u8 *setup; // endpoint 0: the 8 bytes of the request
	u32 setup_physical;
	u8 *data;
	u32 data_physical;
	u32 length; // how much there is to send, or the most that's wanted
	bool in; // (is it from the device ?)
	void *hardware; // (the driver's own)
	// And the rest is only for the library
	usbhost_state state;
	usbhost_memory buffer; // (a usb_answer, and then the data)
	cap_id from; // whose the transfer is (0: ours, and then done says when)
	u32 tag;
	u32 got;
	u64 ends; // (0: never)
	usb_status status; // (why it's broken, or late)
	usb_status result; // (one of ours)
	bool done;
	cap_id clear_from; // its driver wants it to start again (0: it doesn't), and then this is answered
	u32 clear_tag;
} usbhost_endpoint;

// Part of a device: what devmgr calls a device
typedef struct usbhost_interface_s {
	bool told; // does devmgr know about it ?
	u32 id; // our id for it
	cap_id driver; // (0: there isn't one)
	bool off; // that's ended, so its transfers have to stop
	devmgr_bus_get_info asked; // (and then this is answered)
	usb_about about;
} usbhost_interface;

typedef struct usbhost_hub_s {
	u32 ports;
	u32 changed; // which ports have something new (a bit for each. 0 is the hub itself)
	bool failed; // it won't say
} usbhost_hub;

typedef struct usbhost_device_s {
	struct usbhost_controller_s *controller;
	struct usbhost_device_s *parent; // the hub that it's connected to (NULL: it's the controller)
	u32 port; // which of its ports
	u8 address;
	u8 speed; // usb_speed
	u32 root_port, route, depth; // (the ports on the way there, and how many hubs)
	usbhost_endpoint endpoints[32]; // (see usbhost_number)
	usbhost_interface interfaces[USBHOST_INTERFACES];
	usbhost_hub *hub; // (NULL: it isn't one)
	bool gone;
	u8 last_request; // the last thing that it was asked, and how that went (for messages)
	usb_status last_status;
} usbhost_device;

typedef struct usbhost_controller_s {
	struct usbhost_controller_s *next;
	u32 device; // devmgr's id for it
	u32 number;
	u64 base, size; // its registers (or I/O ports)
	u8 irq;
	u32 ports; // (start sets this. They're from 1)
	void *hardware; // (the driver's own)
	// The rest is only for the library
	bool ready, failed;
	bool looked; // has the worker looked at all of its ports ?
	pthread_mutex_t lock;
	pthread_cond_t happened; // the worker has something to do, or what it's waiting for is done
	bool work;
	u32 missed; // how many transfers finished without an interrupt, since the last that had one
	bool unsure; // there's been one of those, so some of its interrupts could be lost
	bool has_irq; // interrupts come. (If not, the worker has to look)
	u32 given_up; // which ports have something that doesn't work (a bit for each)
	usbhost_device *devices[USBHOST_ADDRESSES]; // (by address)
	usbhost_device *fresh; // (the one that hasn't got one)
} usbhost_controller;

// What a port's like. (The driver clears what's changed as it says so)
#define USBHOST_CONNECTED 1
#define USBHOST_CHANGED 2 // something's been plugged in or unplugged since it was last asked

typedef struct usbhost_driver_s {
	const char *name; // (for messages)
	devmgr_info_type registers; // devmgr_io or devmgr_mem
	u32 class; // the controllers that it's for (see DEVMGR_CLASS)
	// Reset it, and start it, with interrupts on. (Nothing else is using it yet.) false: it doesn't work
	bool (*start)(usbhost_controller *c);
	u32 (*port_status)(usbhost_controller *c, u32 port);
	// Reset what's plugged in here. Returns its speed. 0: it didn't work, or isn't for this controller (then it's not
	// USBHOST_CONNECTED any more)
	u32 (*port_reset)(usbhost_controller *c, u32 port);
	bool (*open)(usbhost_device *d, usbhost_endpoint *e);
	void (*close)(usbhost_device *d, usbhost_endpoint *e);
	bool (*begin)(usbhost_device *d, usbhost_endpoint *e); // start its transfer
	void (*stop)(usbhost_device *d, usbhost_endpoint *e); // the controller mustn't use its memory after this
	// Has this transfer finished ? If so, got is how much there was
	bool (*finished)(usbhost_device *d, usbhost_endpoint *e, usb_status *status, u32 *got);
	bool (*interrupted)(usbhost_controller *c); // was an interrupt this controller's ? (And clear it)
	bool (*broken)(usbhost_controller *c); // has it stopped working ?
} usbhost_driver;

// Be the driver. (Returns if it can't)
int usbhost_run(const usbhost_driver *driver);

static inline u32 usbhost_number(u8 address){
	return (address & 0xF) * 2 + ((address & USB_IN) ? 1 : 0);
}

// For the driver
bool usbhost_memory_get(usbhost_memory *m, size_t size); // (it's all 0s)
void usbhost_memory_free(usbhost_memory *m);
// Let go of the lock for this long. (Only the worker can: that's port_reset, open, close and stop)
void usbhost_wait(usbhost_controller *c, u32 ms);
u64 usbhost_now(void); // (in 100ths of a second)
// A slow device that's behind a fast hub: which hub, and which of its ports ? NULL: there isn't one
const usbhost_device *usbhost_fast_hub(const usbhost_device *d, u32 *port);

#endif
