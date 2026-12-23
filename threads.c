#include "extra/threads.h"
#include "sys/os.h"
#include "sys/types.h"
#include <pthread.h>
#include <reent.h>
#include <stdlib.h>

#include "threads.h"

extern void create_thread_helper(void);
__attribute__((visibility("hidden"), noreturn)) void __run_thread(pthread_t thread);

static pthread_mutex_t threads_lock = PTHREAD_MUTEX_INITIALIZER;
// The stack of the thread that exited last, as it can't free its own. (And what's
// known about it, unless something will wait for it)
static void * spare_stack;
static pthread_t spare_thread;

// (with threads_lock)
static void free_spares(void) {
	free(spare_stack);
	free(spare_thread);
	spare_stack = NULL;
	spare_thread = NULL;
}

pthread_t __new_thread(thread_func func, void * param, size_t stack_size)
{
	pthread_mutex_lock(&threads_lock);
	free_spares();
	pthread_mutex_unlock(&threads_lock);

	pthread_t thread = calloc(1, sizeof(struct __pthread));
	if (!thread) return NULL;

	// Sensible thing to do to begin with is to get a stack :-)
	thread->stack = malloc(stack_size);
	if (!thread->stack) {
		free(thread);
		return NULL;
	}
	thread->func = func;
	thread->func_param = param;
	thread->reent = &thread->own_reent;
	_REENT_INIT_PTR_ZEROED(thread->reent);

	thread->stack_top = ((pointer)thread->stack + stack_size) & ~(pointer)15;
	return thread;
}

void __run_thread(pthread_t thread)
{
	set_thread_data(thread);
	thread->func(thread->func_param);
	exit_thread();
}

cap_id __start_thread(pthread_t thread)
{
	// We use our own thread start function (create_thread_helper), which gives
	// what's on the stack to __run_thread
	pointer * start = (pointer *)thread->stack_top - 4; // (4, so it's still aligned)
	start[0] = (pointer)thread;

	// Now we can start the thread
	cap_id result = thread_create((pointer)create_thread_helper, (pointer)start);
	if (result.id == CAP_ALL) {
		free(thread->stack);
		free(thread);
	}
	return result;
}

cap_id create_thread(thread_func func, void * param, size_t stack_size)
{
	pthread_t thread = __new_thread(func, param, stack_size);
	if (!thread) return (cap_id){ CAP_ALL };
	thread->detached = true;
	return __start_thread(thread);
}

bool __detach_thread(pthread_t thread)
{
	pthread_mutex_lock(&threads_lock);
	bool was = thread->detached;
	bool finished = thread->finished;
	thread->detached = true;
	pthread_mutex_unlock(&threads_lock);
	if (!was && finished) free(thread);
	return !was;
}

void exit_thread(void)
{
	pthread_t self = get_thread_data();
	if (!self) { // (thread_create made it, and libc knows nothing about it)
		thread_destroy_self();
		__builtin_unreachable();
	}
	__destroy_values(self);
	if (self->reent == &self->own_reent) _reclaim_reent(self->reent);

	pthread_mutex_lock(&threads_lock);
	free_spares();
	spare_stack = self->stack;
	if (self->stack && self->detached) spare_thread = self;
	// (now pthread_join can free it)
	__atomic_store_n(&self->finished, true, __ATOMIC_RELEASE);
	// Once the lock's released, another thread can free the stack: so nothing
	// can use it between that and the end of this thread (thread_destroy_self)
	__asm__ volatile("movl $0, (%0); int $0x54" : : "r"(&threads_lock.locked) : "memory");
	__builtin_unreachable();
}
