// Plain old mutexes

#ifndef user_locks_h
#define user_locks_h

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

#ifdef __cplusplus
};
#endif

#endif
