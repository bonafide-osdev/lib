#include "extra/threads.h"
#include "sys/os.h"
#include "sys/types.h"
#include <stdlib.h>
#include <pthread.h>

extern void create_thread_helper(void);

static pthread_mutex_t stacks_lock = PTHREAD_MUTEX_INITIALIZER;
// The stack of the thread that exited last. (It can't free its own)
static void * spare_stack;

// (with stacks_lock)
static void free_spare_stack(void) {
	free(spare_stack);
	spare_stack = NULL;
}

cap_id create_thread(thread_func func, void * param, size_t stack_size)
{
	pthread_mutex_lock(&stacks_lock);
	free_spare_stack();
	pthread_mutex_unlock(&stacks_lock);

	// Sensible thing to do to begin with is to get a stack :-)
	void * stack = malloc(stack_size);
	if (!stack) return (cap_id){ CAP_ALL };
	pointer top_of_stack = (pointer) stack + stack_size;
	top_of_stack &= ~(pointer)15;
	
	// We use our own thread start function (create_thread_helper) which calls
	// exit_thread automatically. It takes these off the stack: where the stack
	// is, to keep that for exit_thread; what thread to start; and its parameter
	pointer * start = (pointer *)top_of_stack - 4; // (4, so it's still aligned)
	start[0] = (pointer)stack;
	start[1] = (pointer)func;
	start[2] = (pointer)param;

	// Now we can start the thread
	cap_id result = thread_create((pointer)create_thread_helper, (pointer)start);
	if (result.id == CAP_ALL) {
		free(stack);
	}
	return result;
}

void exit_thread(void) {
	pthread_mutex_lock(&stacks_lock);
	free_spare_stack();
	spare_stack = get_thread_data(); // (NULL for one that create_thread didn't make)
	// Once the lock's released, another thread can free the stack: so nothing
	// can use it between that and the end of this thread (thread_destroy_self)
	__asm__ volatile("movl %1, (%0); int $0x54" : : "r"(&stacks_lock), "r"((u32)PTHREAD_MUTEX_INITIALIZER) : "memory");
	__builtin_unreachable();
}
