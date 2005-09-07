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
static lock stacks_lock = initial_lock;
static struct {
	pointer start;	// (0 when it isn't used)
	size_t size;
} thread_stacks[MAX_TASKS];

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

	// The parameters are pushed last first, so the thread finds them in order
	pointer params[16];
	size_t count = 0;

	va_list args;
	va_start(args, format);
	
	while(*format) {
		if (count == sizeof(params) / sizeof(params[0])) {
			free(stack);
			va_end(args);
			warning("Too many parameters for a thread\n");
			return INVALID_TID;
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
				// (libc reports through printf_bochs: svn r731 commented it out)
				printf_bochs("Unknown format %c\n", *format);
				return INVALID_TID;
		}

		format ++ ;
	}
	
	va_end(args);

	while (count > 0) {
		count--;
		push(params[count], sizeof(pointer));
	}

	// We use our own thread start function which calls exit_thread
	// automatically. It needs to know what thread to start
	push((pointer)func, sizeof(pointer));
	
	// Now we can start the thread
	// We need this lock now so if the thread suddenly exits, it won't
	// do something horrible
	grab_lock(&stacks_lock);
	unsigned slot = 0;
	while (slot < MAX_TASKS && thread_stacks[slot].start != 0) slot++;
	
	tid_t result = INVALID_TID;
	if (slot < MAX_TASKS)
		result = create_thread_sys(create_thread_helper, (void *) top_of_stack);
	
	if (result == INVALID_TID) {
		free(stack);
	} else {
		thread_stacks[slot].start = (pointer)stack;
		thread_stacks[slot].size = stack_size;
	}
	release_lock(&stacks_lock);
	return result;
}

// threads_helper.s: frees the thread's stack (NULL for the main thread's) on
// the spare stack, releases the lock, then ends the thread
extern void exit_thread_helper(lock * stack_lock, void * stack, void * spare_stack_top)
	__attribute__((noreturn));

// The stack a thread exits on, while its own is freed; stacks_lock is held
// meanwhile (4KB: free() could use lots of memory)
static u32 free_stack[1024];

void exit_thread(void) {
	// Which stack is this on? (the kernel can't say which thread this is)
	pointer here = (pointer)__builtin_frame_address(0);
	void * stack = NULL;

	grab_lock(&stacks_lock);
	for (unsigned i = 0; i < MAX_TASKS; i++) {
		if (thread_stacks[i].start != 0 && here - thread_stacks[i].start < thread_stacks[i].size) {
			stack = (void *)thread_stacks[i].start;
			thread_stacks[i].start = 0;
			break;
		}
	}
	exit_thread_helper(&stacks_lock, stack, free_stack + 1023);
}
