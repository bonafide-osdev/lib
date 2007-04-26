#include "extra/threads.h"
#include <stdarg.h>
#include "sys/os.h"
#include "sys/types.h"
#include <stdlib.h>
#include "extra/diag.h"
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

cap_id create_thread(thread_func func, size_t stack_size,
	const char * format, ...)
{
	if (!format) format = "";
	pthread_mutex_lock(&stacks_lock);
	free_spare_stack();
	pthread_mutex_unlock(&stacks_lock);

	// Sensible thing to do to begin with is to get a stack :-)
	void * stack = malloc(stack_size);
	if (!stack) return (cap_id){ CAP_ALL };
	pointer top_of_stack = (pointer) stack + stack_size;
	top_of_stack &= ~(pointer)15;
	
	// Push an item onto the stack
	void push(pointer item, size_t size) {
		top_of_stack -= size;
		((pointer *)top_of_stack)[0] = item;
	}

	// Now we can start pushing things onto the stack

	// The parameters are pushed last first, so the thread finds them in order
	pointer params[16] = { 0 };
	size_t count = 0;

	va_list args;
	va_start(args, format);
	
	while(*format) {
		if (count == sizeof(params) / sizeof(params[0])) {
			free(stack);
			va_end(args);
			warning("Too many parameters for a thread\n");
			return (cap_id){ CAP_ALL };
		}

		switch(*format) {
			case 'p':
				params[count++] = va_arg(args, pointer);
				break;
			
			case 'i':
				params[count++] = (pointer)va_arg(args, int);
				break;
			
			default:
				free(stack);
				va_end(args);
				printf("Unknown format %c\n", *format);
				return (cap_id){ CAP_ALL };
		}

		format ++ ;
	}
	
	va_end(args);

#ifdef __x86_64__
	// (create_thread_helper puts 6 in registers. The stack stays aligned)
	if (count < 6) count = 6;
	if (count % 2 != 0) count++;
#endif
	while (count > 0) {
		count--;
		push(params[count], sizeof(pointer));
	}

	// We use our own thread start function which calls exit_thread
	// automatically. It needs to know what thread to start
	push((pointer)func, sizeof(pointer));
	
	// It also needs to know where the stack is, to keep that for exit_thread
	push((pointer)stack, sizeof(pointer));

	// Now we can start the thread
	cap_id result = thread_create((pointer)create_thread_helper, top_of_stack);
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
