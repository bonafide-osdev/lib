#include "threads.h"
#include "stdarg.h"
#include "os.h"
#include "types.h"
#include "malloc.h"
#include "diag.h"

extern void create_thread_helper(void);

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
	tid_t result = create_thread_sys(create_thread_helper, (void *) top_of_stack);
	
	if (result == INVALID_TID) {
		free(stack);
		return INVALID_TID;
	} else return result;
}
