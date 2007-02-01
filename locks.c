#include "pthread.h"
#include "sys/os.h"

int pthread_mutex_init(pthread_mutex_t *mutex, const void *attr) {
	(void)attr;
	*mutex = PTHREAD_MUTEX_INITIALIZER;
	return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex) {
	(void)mutex;
	return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex) {
	// Atomic exchange; give up our time slice while someone else holds it
	while (__sync_lock_test_and_set(mutex, 1))
		yield();
	return 0;
}

// Be careful. exit_thread (threads.c) has to unlock a mutex by setting its value to 0
// (it can't call this because at that point it doesn't have a stack).
int pthread_mutex_unlock(pthread_mutex_t *mutex) {
	__sync_lock_release(mutex);
	return 0;
}
