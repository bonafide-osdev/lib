// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// The shared libraries that a program has: loader fills this in before it starts, for how it
// starts (cstart.c) to call their constructors. It's in libc.so.

#ifndef _LIBRARIES_H
#define _LIBRARIES_H

#include <stddef.h>

#define __MAX_LIBRARIES 16

typedef void (*__library_function)(void);

// Ones without either aren't here. What a library needs is before it
struct __library {
	const __library_function *constructors;
	size_t constructor_count;
	const __library_function *destructors;
	size_t destructor_count;
};

extern struct __library __libraries[__MAX_LIBRARIES];

void __call_library_constructors(void);
void __call_library_destructors(void);

#endif
