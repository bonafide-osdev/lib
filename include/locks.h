// Plain old mutexes

#ifndef user_locks_h
#define user_locks_h

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
	
// Declare it as lock foo = initial_lock
typedef unsigned int lock;
#define initial_lock 0

// grab_lock(&foo)
void grab_lock(lock * l);

// release_lock(&foo)
void release_lock(lock * l);

// Get the global lock thingy for system startup
void grab_startup_lock(void);

// Release it
void release_startup_lock(void);
	
// This will find a thread given by an IPC name and cache it in the
// place you store. It will also use locks to make it thread-safe.
thread_num find_ipc_threadsafe(const char * name, lock * l, thread_num * store);

#ifdef __cplusplus
};
#endif

#endif
