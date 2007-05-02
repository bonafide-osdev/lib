// What libc knows about each thread: the kernel keeps a pointer to it (set_thread_data).
// This is only for libc itself (pthread_t is a pointer to one).

#ifndef libc_threads_h
#define libc_threads_h

#include <pthread.h>
#include <reent.h>

#include "extra/threads.h"

struct __key_value;

struct __pthread {
	void *stack; // (NULL: it's the first one)
	pointer stack_top;
	thread_func func; // what it runs
	void *func_param;
	bool detached; // nothing will wait for it: it's freed when it ends
	bool finished; // (it isn't looked at by the thread itself after this is set)

	struct _reent *reent; // newlib's: errno, and so on
	struct _reent own_reent;
	struct __key_value *values; // for pthread_setspecific

	// pthread_create's
	void *(*start)(void *);
	void *param;
	void *result;
};

void __init_threads(void); // (cstart.c calls it before anything else)

// Make a thread, which __start_thread starts (or frees, if it can't, and returns CAP_ALL)
pthread_t __new_thread(thread_func func, void *param, size_t stack_size);
cap_id __start_thread(pthread_t thread);
// (false: it's detached already)
bool __detach_thread(pthread_t thread);
void __destroy_values(pthread_t self);

#endif
