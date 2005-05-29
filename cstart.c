/*
 * The C side of starting a program (svn r688): start.s sets up the stack and
 * calls __BFOS_start, which starts libc, runs the C++ constructors, runs the
 * program and shuts it all down again.
 *
 * The constructor list walk is from http://www.invalidsoftware.net/os/?the_id=11
 * Note - The list is not sorted into order of precedence, in a complex
 * hierarchy the constructors could be called in an incorrect order!
 */

#include <stddef.h>
#include "os.h"

#define weak_alias(aliasTarget, function) function __attribute__((weak, alias(#aliasTarget)))

void __BFOS_start(void) __attribute__((noreturn));	// called by start.s
void __cxa_pure_virtual(void);
int main(int argc, char **argv);

static void __BFOS_stub(void) {}

// Programs give entry() or main(); this main runs entry() for those that
// give entry()
int __attribute__((weak)) main(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	entry();
	return 0;
}

// libc's own start and end, when the program uses them
weak_alias(__BFOS_stub, void __stdio_startup(void));
weak_alias(__BFOS_stub, void __fenv_startup(void));
weak_alias(__BFOS_stub, void __stdio_shutdown(void));

// The lists are made by the link scripts: each starts with its length and
// ends with 0
extern void (*__CTOR_LIST__)(void);
extern void (*__DTOR_LIST__)(void);

static void call_list(void (**list)(void))
{
	// the first word is the number of functions
	int total = *(int *)list;

	for (list++; total > 0; total--, list++)
		(*list)();
}

void __BFOS_start(void)
{
	// Start libc, before the constructors since they may use it (svn's ran
	// them first)
	__stdio_startup();
	__fenv_startup();

	call_list(&__CTOR_LIST__);	// C++ constructors

	main(0, NULL);

	// The last thread shuts the program down; others leave it running
	if (thread_count() == 1) {
		call_list(&__DTOR_LIST__);	// C++ destructors
		__stdio_shutdown();
		exit_process();
	}
	exit_thread_sys();
}

// Called for a pure virtual function that wasn't overridden: dies
void __cxa_pure_virtual(void)
{
	// Don't call print because it will link in lots of stuff
	*(volatile char *)0 = 0;
}

// The top of the main thread's stack, for phobos's garbage collector (start.s
// sets it)
void * tos_addr;
