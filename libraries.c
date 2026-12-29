// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/*
 * Shared libraries' constructors and destructors. (A program without any
 * shared libraries has none of these: they're in its own lists)
 */

#include "extra/libraries.h"

struct __library __libraries[__MAX_LIBRARIES];

void __call_library_constructors(void)
{
	for (size_t i = 0; i < __MAX_LIBRARIES; i++)
		// (from the end, as a program's are)
		for (size_t j = __libraries[i].constructor_count; j > 0; j--)
			__libraries[i].constructors[j - 1]();
}

void __call_library_destructors(void)
{
	// (in the opposite order)
	for (size_t i = __MAX_LIBRARIES; i > 0; i--)
		for (size_t j = 0; j < __libraries[i - 1].destructor_count; j++)
			__libraries[i - 1].destructors[j]();
}

// The top of the main thread's stack, for D's garbage collector (start.s sets
// it). It's here as libd.so can't use what's only in programs
void *tos_addr;
