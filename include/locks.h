// Plain old mutexes

#ifndef user_locks_h
#define user_locks_h

// Declare it as lock foo = initial_lock
typedef volatile unsigned int lock;
#define initial_lock 0

// grab_lock(&foo)
void grab_lock(lock * l);

// release_lock(&foo)
void release_lock(lock * l);

#endif
