#include "locks.h"
#include "os.h"

void grab_lock(lock * l) {
	__asm__ volatile(
		".0:"
		"movl $1, %%eax\n"
		"xchgl %%eax, (%%edx)\n"
		"orl %%eax, %%eax\n"
		"jnz .0" : : "edx"(l) : "eax", "cc");
}

void release_lock(lock * l) {
	*l = 0;
}
