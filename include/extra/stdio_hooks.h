#ifndef _EXTRA_STDIO_HOOKS_H
#define _EXTRA_STDIO_HOOKS_H

#include "sys/types.h"

// What libc does with stdin, stdout and stderr, instead of using the debug port. NULL:
// it does what it always did. (libthing sets these: see __libc_set_default_output)
typedef struct stdio_hooks_s {
	bool (*write)(const void *data, size_t length);
	size_t (*read)(void *data, size_t max); // waits for something (0: there's no more)
} stdio_hooks;

void __libc_set_stdio(const stdio_hooks *hooks);
// What NULL means, for a program that another one started (see extra/program_io.h)
void __libc_set_first_stdio(const stdio_hooks *hooks);

#endif
