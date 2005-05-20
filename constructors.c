/*
 * this is taken from http://www.invalidsoftware.net/os/?the_id=11
 * Note - The list is not sorted into order of precedence, in a complex 
 * hierarchy the constructors could be called in an incorrect order!
 */

#include "os.h"
#include "types.h"

// Called from start.s around entry()
void _main(void);
void _atexit(void);

// The lists are made by user-link.ld: each starts with its length and
// ends with 0
extern void (*__CTOR_LIST__)(void);
extern void (*__DTOR_LIST__)(void);

void _main(void)
{
	//Walk and call the constructors in the ctor_list
	
	//hold current constructor in list
	void (**constructor)(void) = &__CTOR_LIST__;
	
	//the first int is the number of constructors
	int total = *(int *)constructor;
	
	//increment to first constructor
	constructor++;
	
	while(total) {
		(*constructor)();
		total--;
		constructor++;
	}
}

void _atexit(void)
{
	if (thread_count() != 1) return;

	//Walk and call the deconstructors in the dtor_list
	
	//hold current deconstructor in list
	void (**deconstructor)(void) = &__DTOR_LIST__ ;
	
	//the first int is the number of deconstructors
	int total = *(int *)deconstructor ;
	
	//increment to first deconstructor
	deconstructor++ ;
	
	while(total) {
		(*deconstructor)();
		total--;
		deconstructor++;
	}
}

// Called for a pure virtual function that wasn't overridden: dies
void __cxa_pure_virtual(void);
void __cxa_pure_virtual(void) {
	// Don't call print because it will link in lots of stuff
	*(volatile char *)0 = 0;
}

// The top of the main thread's stack, for phobos's garbage collector (start.s
// sets it)
void * tos_addr;
