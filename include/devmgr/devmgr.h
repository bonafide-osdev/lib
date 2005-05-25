// This "waiting for something interesting to happen" thingy is probably useful
// in more things than devmgr (like for finding out when processes exit).
// Maybe we can do something better in new-kernel.

//
// Functions for using the device manager
//

#ifndef devmgr_h
#define devmgr_h

#include "types.h"

typedef u32 hash_t;
typedef thread_num device_t;

#ifdef __cplusplus
extern "C" {
#endif

//
// Driver-loading functions
//

// Returns a hashed form of a driver name. Start the hash at 0.
// This is used by the devmgr to identify drivers.
hash_t hash_str(hash_t old, const char * s);
hash_t hash_int(hash_t old, unsigned long u);

// Add a new device and associate it with the given driver
// The device manager will start up the driver and pass it
// the data given as well (for initialisation).
device_t new_device(device_t parent, hash_t driver, void * data, size_t size);

// Begin to remove a device.
// This will send an IPC to the device to tell it to remove itself.
// Hmm... we want this depth-first.
	
// Tries to dispatch an IPC from the device manager.
// Returns true if it was a device manager message.
// It can call the callbacks given below
bool dispatch_devmgr_ipc(thread_num from, u32 code, void * data, size_t size);

// Callbacks which dispatch_devmgr_ipc can call.

// Called when some device has added you as a child.
// data is the data passed by the parent device.
// device_type is specified in the device database...
// I'll explain later.
bool cb_new_device(device_t parent, device_t yourself, unsigned device_type,
	void * data, size_t size);
	
#ifdef __cplusplus
};
#endif
	
#endif
