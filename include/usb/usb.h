//              ---- usb.h ----
// this source code (making up part of the USB interface)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// What a USB device's driver and the USB controller's say to each other. Each of a device's interfaces is a device to
// devmgr, so a keyboard with a mouse in it can have a driver for each. libusb has functions for all of this.
// The driver has a cap for each interface (from devmgr_dev_connect), so nothing here has to say which one it is

#ifndef _USB_USB_H
#define _USB_USB_H

#include "sys/types.h"
#include "sys/cap.h"

#define USB_ABOUT 0x05BA
#define USB_TRANSFER 0x05B7

typedef struct usb_packet_s {
	u32 type;
	u32 data_length; // how much there is after this header
} usb_packet;

typedef enum { usb_control = 0, usb_isochronous, usb_bulk, usb_interrupt } usb_endpoint_type;
#define USB_IN 0x80 // (part of an endpoint's address) it's from the device
#define USB_ENDPOINTS 8 // (the most that an interface can have here)

typedef struct usb_endpoint_s {
	u8 address;
	u8 type; // usb_endpoint_type
	u16 packet; // the most that it sends at once
} usb_endpoint;

typedef enum { usb_full = 1, usb_low, usb_high, usb_super, usb_super_plus } usb_speed;

// (USB_ABOUT) what is it ? The driver sends only the header, and this is the answer
typedef struct usb_about_s {
	usb_packet header;
	u16 vendor, product, version;
	u8 speed; // usb_speed
	u8 number; // of the interface
	u8 class, subclass, protocol;
	u8 endpoints; // how many it has, besides endpoint 0
	usb_endpoint endpoint[USB_ENDPOINTS];
} usb_about;

// The most data that one transfer can have
#define USB_DATA_MAX 8192

// (USB_TRANSFER) send some data to an endpoint, or get some from it. Each endpoint does one at a time: usb_busy if it
// hasn't finished the last
typedef struct usb_transfer_s {
	usb_packet header;
	u32 tag; // comes back with the answer, so whoever asked knows what it's for
	u32 time; // how long it has, in ms (0: for ever)
	u8 endpoint; // its address. 0: a control transfer, and then it's what the next four say
	u8 request_type; // (USB_IN: the data's from the device)
	u8 request;
	u8 pad;
	u16 value, index;
	u32 length; // how much data there is, or the most that's wanted
	char data[]; // (if it's to the device)
} usb_transfer;

typedef enum {
	usb_ok = 1,
	usb_stalled, // it can't do that. (It's ready for the next: its halt has been cleared)
	usb_failed, // it couldn't be understood
	usb_timed_out,
	usb_gone, // it's been unplugged, or the controller's driver has ended
	usb_busy,
	usb_bad // it doesn't have that endpoint, or that's too much data
} usb_status;

// (USB_TRANSFER) and the answer
typedef struct usb_answer_s {
	usb_packet header;
	u32 tag;
	u32 status; // usb_status
	u32 length; // how much there was
	u32 pad;
	char data[]; // (if it's from the device)
} usb_answer;

// Some of what a control transfer can say. request_type is who it's from, what sort it is, and what it's to
#define USB_STANDARD 0x00
#define USB_CLASS 0x20
#define USB_VENDOR 0x40
#define USB_TO_DEVICE 0
#define USB_TO_INTERFACE 1
#define USB_TO_ENDPOINT 2
#define USB_TO_OTHER 3 // (a hub's port)
#define USB_GET_STATUS 0
#define USB_CLEAR_FEATURE 1
#define USB_SET_FEATURE 3
#define USB_GET_DESCRIPTOR 6
#define USB_SET_CONFIGURATION 9
// Descriptors (these are the top half of value)
#define USB_DESCRIPTOR_DEVICE 1
#define USB_DESCRIPTOR_CONFIGURATION 2
#define USB_DESCRIPTOR_STRING 3
#define USB_DESCRIPTOR_INTERFACE 4
#define USB_DESCRIPTOR_ENDPOINT 5

// Classes
#define USB_CLASS_HID 3
#define USB_CLASS_STORAGE 8
#define USB_CLASS_HUB 9

// ---- libusb. These wait for the answer (and only have room for one thread) ----
typedef struct usb_device_s {
	u32 id; // what devmgr calls it
	cap_id cap;
	usb_about about;
} usb_device;

// devmgr has sent the cap that devmgr_dev_connect asked for: find out what it is. false: it's gone already
bool usb_open(usb_device *device, u32 id, cap_id cap);
// It's gone, so free the cap
void usb_close(usb_device *device);
// Which endpoint is the first of this sort ? in: USB_IN, or 0. (0: there isn't one)
u8 usb_find_endpoint(const usb_device *device, usb_endpoint_type type, u8 in);
// length is how much there is (or how much is wanted), and then how much there was. It can be NULL if there's none
usb_status usb_control_transfer(const usb_device *device, u8 request_type, u8 request, u16 value, u16 index, void *data, u32 *length);
usb_status usb_data_transfer(const usb_device *device, u8 endpoint, void *data, u32 *length, u32 time);

// These don't: a usb_answer comes later. (Don't use those above while there's one that hasn't)
bool usb_start_control(const usb_device *device, u32 tag, u8 request_type, u8 request, u16 value, u16 index, const void *data, u32 length);
bool usb_start_read(const usb_device *device, u32 tag, u8 endpoint, u32 length);

#endif
