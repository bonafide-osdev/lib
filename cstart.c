/*
 * The C side of starting a program: start.s sets up the stack and calls
 * __BFOS_start, which runs the C++ constructors, and then the program. newlib
 * needs no starting of its own, and its exit shuts it all down again.
 */

#include <stdlib.h>
#include <unistd.h>

#include "extra/libraries.h"
#include "extra/file_hooks.h"
#include "extra/program_io.h"
#include "extra/signals.h"
#include "sys/os.h"
#include "threads.h"

void __BFOS_start(pointer *block) __attribute__((noreturn));	// called by start.s
void __cxa_pure_virtual(void);
int main(int argc, char **argv, char **environment);

// The lists are made by the link scripts, which say where each starts and ends
typedef void (*function)(void);
extern function __CTOR_LIST__[], __CTOR_END__[];
extern function __DTOR_LIST__[], __DTOR_END__[];
#pragma weak __CTOR_LIST__
#pragma weak __CTOR_END__
#pragma weak __DTOR_LIST__
#pragma weak __DTOR_END__

// The compiler for BFOS uses ld's own link script, which has these lists instead
extern function __preinit_array_start[] __attribute__((weak)), __preinit_array_end[] __attribute__((weak));
extern function __init_array_start[] __attribute__((weak)), __init_array_end[] __attribute__((weak));
extern function __fini_array_start[] __attribute__((weak)), __fini_array_end[] __attribute__((weak));

// Only what that compiler makes has it: see start_posix.c
extern void __start_posix(const char *name) __attribute__((weak));

static void call_constructors(void)
{
	// A library that uses another is linked before it, so its constructors
	// are before the other's in the list. They're called from the end, as
	// they may use what the other library's set up.
	for (size_t i = __CTOR_END__ - __CTOR_LIST__; i > 0; i--)
		__CTOR_LIST__[i - 1]();
	// (these are in the order that they're to be called)
	for (size_t i = 0; i < (size_t)(__preinit_array_end - __preinit_array_start); i++)
		__preinit_array_start[i]();
	for (size_t i = 0; i < (size_t)(__init_array_end - __init_array_start); i++)
		__init_array_start[i]();
}

static void call_destructors(void)
{
	// (in the opposite order)
	for (size_t i = __fini_array_end - __fini_array_start; i > 0; i--)
		__fini_array_start[i - 1]();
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
		if (*block != 0)
			environ = (char **)block;
		while (*block++ != 0) ;
		cap_id connection = { CAP_ALL }, signals = { CAP_ALL };
		const char *files = NULL;
		bool replaces = false;
		for (; block[0] != 0; block += 2) {
			if (block[0] == PROGRAM_CONNECTION)
				connection.id = (u32)block[1];
			else if (block[0] == PROGRAM_SIGNALS)
				signals.id = (u32)block[1];
			else if (block[0] == PROGRAM_ID)
				__set_pid((int)block[1]);
			else if (block[0] == PROGRAM_DIRECTORY)
				chdir((const char *)block[1]);
			else if (block[0] == PROGRAM_FILES)
				files = (const char *)block[1];
			else if (block[0] == PROGRAM_REPLACES)
				replaces = (block[1] != 0);
		}
		if (replaces) {
			cap_destroy(signals); // (nothing comes from it: it gets the other one's)
			__program_take_over(connection);
		} else {
			if (connection.id != CAP_ALL)
				__program_connected(connection, files);
			if (signals.id != CAP_ALL)
				__signals_from(signals);
		}
	}
	// (before any that the constructors add, so it's the last to run)
	atexit(call_destructors);
	__call_library_constructors();
	if (__start_posix != NULL)
		__start_posix(argv[0]);
	call_constructors();

	// (this shuts the program down whether or not it has other threads: the
	// kernel can't say how many there are yet)
	exit(main(argc, argv, environ));
}

// Called for a pure virtual function that wasn't overridden: dies
void __cxa_pure_virtual(void)
{
	// Don't call print because it will link in lots of stuff
	*(volatile char *)0 = 0;
}
