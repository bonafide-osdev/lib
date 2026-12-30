// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// this is the header file for libdraw, which draws into memory
// all the functions should be prefixed draw_

#ifndef _DRAW_H
#define _DRAW_H

#include "sys/types.h"
#include "video/screen.h"

#define DRAW_RGB(red, green, blue) (((draw_colour)(red) << 16) | ((draw_colour)(green) << 8) | (draw_colour)(blue))
typedef u32 draw_colour;

// Something to draw on. A part of one can be another, with the same row
typedef struct draw_picture_s {
	draw_colour *pixels; // the top left one
	u32 width;
	u32 height;
	u32 row; // how many pixels there are from the start of one row to the start of the next
} draw_picture;

// (What's outside of a picture isn't drawn, for all of these)

// A rectangle of one colour
void draw_fill(const draw_picture *on, int x, int y, int width, int height, draw_colour colour);
// A rectangle of another picture. (Or the same one, even if some of it's in both)
void draw_copy(const draw_picture *on, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height);
// The same, but some of it can be seen through: the top 8 bits of each pixel are how solid it is (255 is all of it), and its
// colours have already been made that much darker. (They can't be the same picture)
void draw_blend(const draw_picture *on, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height);

// A font. Every character is the same size
typedef struct draw_font {
	u32 width;
	u32 height;
	const unsigned char *chars; // for all 256, a bit for each pixel. Each row starts with a new byte
} draw_font;

// One that can be read on a screen with this many pixels in a row
const draw_font *draw_font_for(u32 screen_width);
// Some text, in one row. (x, y) is its top left
void draw_text(const draw_picture *on, const draw_font *font, int x, int y, const char *text, size_t length, draw_colour colour, draw_colour behind);

// Can draw_show do this sort of screen ?
bool draw_can_show(const struct screen_info *screen);
// Copy a rectangle of a picture to a screen, whose memory is here
void draw_show(const struct screen_info *screen, volatile void *memory, int x, int y, const draw_picture *from, int from_x, int from_y, int width, int height);

#endif
