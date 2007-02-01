#ifndef user_cap_h
#define user_cap_h

#include "sys/types.h"

// This is how a capability ID (in any cap_table) is made up
typedef union {
	u32 id;
	struct {
		unsigned index:20;   // index into the array
		unsigned version:12; // version number, incremented whenever
		                     // the capability is destroyed
	} split;
} cap_id;
#define CAP_ALL 0 // (an id) any of them (for ipc_recv), or none

#endif
