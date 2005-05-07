#ifndef devmgr_ipc_h
#define devmgr_ipc_h

#include "types.h"
#include "devmgr.h"

thread_num find_devmgr_thread(void);

// Low-level IPC structures and codes
// as used by libdevmgr and devmgr
struct devmgr_request {
	// Send this IPC to devmgr to make a new device
	// (fill in everything except device_type and yourself).
	// If you receive it, a new device wants you as
	// a driver.
	// size is the amount of data (in bytes) which follows
	// (starting at &data[0])
	union {
		struct {
			device_t parent;
			device_t yourself;
			hash_t driver;
			unsigned device_type;
			size_t size;
		
			u64 data[0];
		} new_device;
		
		device_t myself;	
	} all;
};

enum codes { code_new_device = 456, code_new_success, code_new_failure,
	code_new_result };

#endif
