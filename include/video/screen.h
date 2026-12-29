// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _VIDEO_SCREEN_H
#define _VIDEO_SCREEN_H

#include "sys/types.h"

// What's in the boot module called "screen" (see get_module_name). There's only one if the boot loader set a graphics
// mode: if not, it's text. (It isn't a program, so its type is x. The kernel or initldr made it, and they
// have a copy of this)
struct screen_info {
	u32 size; // of this
	u32 address_low; // where the screen's memory is
	u32 address_high;
	u32 pitch; // how many bytes each row has
	u32 width;
	u32 height;
	u32 bits; // how many each pixel has
	u8 red_at, red_bits; // where red is in a pixel, and how many bits it has
	u8 green_at, green_bits;
	u8 blue_at, blue_bits;
	u8 pad[2];
};

#define SCREEN_MODULE "screen x" // that module's name

#endif
