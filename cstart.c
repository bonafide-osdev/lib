/*
 * The C side of starting a program: start.s sets up the stack and calls
 * __BFOS_start, which runs the C++ constructors, and then the program. newlib
 * needs no starting of its own, and its exit shuts it all down again.
 */

#include <stdlib.h>

#include "extra/libraries.h"
#include "extra/program_io.h"
#include "sys/cap.h"
#include "threads.h"

void __BFOS_start(pointer *block) __attribute__((noreturn));	// called by start.s
void __cxa_pure_virtual(void);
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
	__call_library_destructors();
}

// (block is what loader gives it: see extra/program_io.h. The kernel gives loader none, nor
// does loader for what it starts at boot)
void __BFOS_start(pointer *block)
{
	static char name[] = "program";
	static char *no_arguments[] = { name, NULL };
	int argc = 1;
	char **argv = no_arguments;
	__init_threads();
	if (block != NULL) {
		argc = (int)*block++;
		argv = (char **)block;
		block += argc + 1;
		while (*block++ != 0) ; // (the environment)
		for (; block[0] != 0; block += 2) {
			if (block[0] == PROGRAM_CONNECTION)
				__program_connected((cap_id){ .id = (u32)block[1] });
		}
	}
	// (before any that the constructors add, so it's the last to run)
	atexit(call_destructors);
	__call_library_constructors();
	call_constructors();

	// (this shuts the program down whether or not it has other threads: the
	// kernel can't say how many there are yet)
	exit(main(argc, argv));
}

// Called for a pure virtual function that wasn't overridden: dies
void __cxa_pure_virtual(void)
{
	// Don't call print because it will link in lots of stuff
	*(volatile char *)0 = 0;
}
