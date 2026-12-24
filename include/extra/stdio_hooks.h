#ifndef _EXTRA_STDIO_HOOKS_H
#define _EXTRA_STDIO_HOOKS_H

#include "sys/types.h"

// What libc does with stdin, stdout and stderr, instead of using the debug port. NULL:
// it does what it always did. (libthing sets these: see __libc_set_default_output)
typedef struct stdio_hooks_s {
	bool (*write)(const void *data, size_t length);
	size_t (*read)(void *data, size_t max); // waits for something (0: there's no more)
	size_t (*try_read)(void *data, size_t max); // doesn't wait (0: there's nothing yet). NULL: it can't
} stdio_hooks;

void __libc_set_stdio(const stdio_hooks *hooks);
// What NULL means, for a program that another one started (see extra/program_io.h)
void __libc_set_first_stdio(const stdio_hooks *hooks);

// Read from stdin if there's something there. (What stdio has read already isn't.) -1: it can't say
int __libc_try_read(void *data, size_t max);
// Put something back, for whatever reads stdin next. (It comes after what's been put back before.)
// What there's no room for is lost
void __libc_unread(const void *data, size_t length);

#endif
