/*
 * The C side of starting a program (svn r688): start.s sets up the stack and
 * calls __BFOS_start, which starts libc, runs the C++ constructors, runs the
 * program and shuts it all down again.
 */

#include <stddef.h>
#include <stdlib.h>
#include "os/os.h"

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

// libc's own start and end, when the program uses them. libvfs and
// libconsole make their streams libthing things for stdio (svn r696: svn
// called those two always, which linked them into every program)
weak_alias(__BFOS_stub, void __vfs_startup(void));
weak_alias(__BFOS_stub, void __console_startup(void));
weak_alias(__BFOS_stub, void __stdio_startup(void));
weak_alias(__BFOS_stub, void __fenv_startup(void));
weak_alias(__BFOS_stub, void __stdio_shutdown(void));

// The lists are made by the link scripts: each starts with its length and
// ends with 0
extern void (*__CTOR_LIST__)(void);
extern void (*__DTOR_LIST__)(void);

static void call_constructors(void)
{
	// the first word is the number of functions
	void (**list)(void) = &__CTOR_LIST__;

	// A library that uses another is linked before it, so its constructors
	// are before the other's in the list. They're called from the end, as
	// they may use what the other library's set up.
	for (int i = *(int *)list; i > 0; i--)
		list[i]();
}

static void call_destructors(void)
{
	void (**list)(void) = &__DTOR_LIST__;
	int total = *(int *)list;

	// (in the opposite order)
	for (int i = 1; i <= total; i++)
		list[i]();
}

// The end of the program: the destructors (stdlib's runs the atexit
// handlers), then stdio's streams are flushed and closed. exit() calls it too
void __BFOS_fini(void);
void __BFOS_fini(void)
{
	call_destructors();
	__stdio_shutdown();
}

void __BFOS_start(void)
{
	// Start libc (things before stdio, which opens its streams as them),
	// before the constructors since they may use it (svn's ran them first)
	__vfs_startup();
	__console_startup();
	__stdio_startup();
	__fenv_startup();

	call_constructors();	// C++ constructors

	main(0, NULL);

	// (this shuts the program down whether or not it has other threads: the
	// kernel can't say how many there are yet)
	__BFOS_fini();
	_Exit(0);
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
