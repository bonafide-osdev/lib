/*
 * The C side of starting a program: start.s sets up the stack and calls
 * __BFOS_start, which runs the C++ constructors, and then the program. newlib
 * needs no starting of its own, and its exit shuts it all down again.
 */

#include <stdlib.h>

void __BFOS_start(void) __attribute__((noreturn));	// called by start.s
void __cxa_pure_virtual(void);
extern void *tos_addr;
int main(int argc, char **argv);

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

void __BFOS_start(void)
{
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
