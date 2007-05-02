#include <stdlib.h>
#include <sys/lock.h>

#include "sys/os.h"

// newlib's own locks (its misc/lock.c says what they're for). All of these can be
// locked again by the thread that has them, though only some need that
struct __lock {
	u32 owner; // one more than the thread's cap (0: nothing has it)
	u32 depth;
};

struct __lock __lock___sfp_recursive_mutex;
struct __lock __lock___atexit_recursive_mutex;
struct __lock __lock___at_quick_exit_mutex;
struct __lock __lock___malloc_recursive_mutex;
struct __lock __lock___env_recursive_mutex;
struct __lock __lock___tz_mutex;
struct __lock __lock___dd_hash_mutex;
struct __lock __lock___arc4random_mutex;

// (a stream has one. If there's no memory for it, it goes without: this can't fail)
void __retarget_lock_init_recursive(_LOCK_T *lock) {
	*lock = calloc(1, sizeof(struct __lock));
}

void __retarget_lock_close_recursive(_LOCK_T lock) {
	free(lock);
}

int __retarget_lock_try_acquire_recursive(_LOCK_T lock) {
	if (lock == NULL)
		return 1;
	u32 self = thread_selfid().id + 1;
	if (__atomic_load_n(&lock->owner, __ATOMIC_RELAXED) != self
		&& !__sync_bool_compare_and_swap(&lock->owner, 0, self))
		return 0;
	lock->depth++;
	return 1;
}

void __retarget_lock_acquire_recursive(_LOCK_T lock) {
	while (!__retarget_lock_try_acquire_recursive(lock))
		yield();
}

void __retarget_lock_release_recursive(_LOCK_T lock) {
	if (lock != NULL && --lock->depth == 0)
		__atomic_store_n(&lock->owner, 0, __ATOMIC_RELEASE);
}

void __retarget_lock_init(_LOCK_T *lock) {
	__retarget_lock_init_recursive(lock);
}

void __retarget_lock_close(_LOCK_T lock) {
	__retarget_lock_close_recursive(lock);
}

int __retarget_lock_try_acquire(_LOCK_T lock) {
	return __retarget_lock_try_acquire_recursive(lock);
}

void __retarget_lock_acquire(_LOCK_T lock) {
	__retarget_lock_acquire_recursive(lock);
}

void __retarget_lock_release(_LOCK_T lock) {
	__retarget_lock_release_recursive(lock);
}
