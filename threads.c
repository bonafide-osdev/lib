#include "threads.h"
#include "stdarg.h"
#include "os.h"
#include "types.h"
#include "malloc.h"
#include "diag.h"
#include "locks.h"

extern void create_thread_helper(void);

// We, er, know MAX_TASKS :-)
// This is only temporary - we don't have
// thread local storage or anything yet
#define MAX_TASKS 100
lock stacks_lock;
void * thread_stacks[MAX_TASKS];

tid_t create_thread(thread_func func, size_t stack_size,
	const char * format, ...)
{
	if (!format) format = "";
	
	// Sensible thing to do to begin with is to get a stack :-)
	void * stack = (void *) malloc(stack_size);
	pointer top_of_stack = (pointer) stack + stack_size;
	top_of_stack &= 0xFFFFFFF0;
	
	// Push an item onto the stack
	void push(pointer item, size_t size) {
		top_of_stack -= size;
		((pointer *)top_of_stack)[0] = item;
	}

	// Now we can start pushing things onto the stack

	va_list args;
	va_start(args, format);
	
	while(*format) {
		pointer p;
		int i;
		
		switch(*format) {
			case 'p':
				p = va_arg(args, pointer);
				push(p, sizeof(pointer));
				break;
			
			case 'i':
				i = va_arg(args, int);
				push(i, sizeof(int));
				break;
			
			default:
				free(stack);
				va_end(args);
				warning("Unknown format %c\n", *format);
				return INVALID_TID;
		}

		format ++ ;
	}
	
	va_end(args);

	// We use our own thread start function which calls exit_thread
	// automatically. It needs to know what thread to start
	push((pointer)func, sizeof(pointer));
	
	// Now we can start the thread
	// We need this lock now so if the thread suddenly exits, it won't
	// do something horrible
	grab_lock(&stacks_lock);
	tid_t result = create_thread_sys(create_thread_helper, (void *) top_of_stack);
	
	if (result == INVALID_TID) {
		free(stack);
		release_lock(&stacks_lock);
		return INVALID_TID;
	} else {
		thread_stacks[result >> 12] = stack;
		release_lock(&stacks_lock);
		return result;
	}
}
