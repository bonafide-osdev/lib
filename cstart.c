/*
 * The C side of starting a program: start.s sets up the stack and calls
 * __BFOS_start, which runs the C++ constructors, and then the program. newlib
 * needs no starting of its own, and its exit shuts it all down again.
 */

#include <stdlib.h>

#include "threads.h"

void __BFOS_start(void) __attribute__((noreturn));	// called by start.s
void __cxa_pure_virtual(void);
extern void *tos_addr;
int main(int argc, char **argv);

// The lists are made by the link scripts, which say where each starts and ends
typedef void (*function)(void);
extern function __CTOR_LIST__[], __CTOR_END__[];
extern function __DTOR_LIST__[], __DTOR_END__[];

static void call_constructors(void)
{
	// A library that uses another is linked before it, so its constructors
	// are before the other's in the list. They're called from the end, as
	// they may use what the other library's set up.
	for (size_t i = __CTOR_END__ - __CTOR_LIST__; i > 0; i--)
		__CTOR_LIST__[i - 1]();
}

static void call_destructors(void)
{
	// (in the opposite order)
	for (size_t i = 0; i < (size_t)(__DTOR_END__ - __DTOR_LIST__); i++)
		__DTOR_LIST__[i]();
}

void __BFOS_start(void)
{
	__init_threads();
	// (before any that the constructors add, so it's the last to run)
	atexit(call_destructors);
	call_constructors();

	// (nothing can say what the arguments are yet)
	static char name[] = "program";
	static char *argv[] = { name, NULL };

	// (this shuts the program down whether or not it has other threads: the
	// kernel can't say how many there are yet)
	exit(main(1, argv));
}

// Called for a pure virtual function that wasn't overridden: dies
void __cxa_pure_virtual(void)
{
	// Don't call print because it will link in lots of stuff
	*(volatile char *)0 = 0;
}

// The top of the main thread's stack, for phobos's garbage collector (start.s
// sets it)
void *tos_addr;
