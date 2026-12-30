// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// What the graphics engine (GE), the console and a screen's driver say to each other.
// The console has the screens, keyboards and mice, and lends them to GE when someone wants their windows. GE shares some
// memory with the screen's driver, draws in that, and says which parts to show. So GE doesn't need any right to use hardware

#ifndef _GRAPHICS_ENGINE_H
#define _GRAPHICS_ENGINE_H

#include "sys/types.h"
#include "sys/cap.h"
#include "console/console.h"

#define GRAPHICS_SERVICE "graphics-engine" // (for auth_get_service. Only the system can use it for now)

// What every one of these starts with
typedef struct graphics_packet_s {
	u32 type;
	u32 data_length; // how much there is after this header
} graphics_packet;

// ---- From the console to GE. (There are no answers) ----
#define GRAPHICS_SCREEN 0x6E10
#define GRAPHICS_ENTER 0x6E11
#define GRAPHICS_LEAVE 0x6E12
#define GRAPHICS_KEY 0x6E13
#define GRAPHICS_POINTER 0x6E14

// (GRAPHICS_SCREEN) there's a screen, and a cap to talk to its driver with is sent with this. If GE knew one with this id,
// its driver has been started again
typedef struct graphics_screen_s {
	graphics_packet header;
	u32 screen; // the console's id for it
	u32 width;
	u32 height;
} graphics_screen;

// (GRAPHICS_ENTER) this user's windows are what the screen shows now, and keys and the mouse are for them
typedef struct graphics_enter_s {
	graphics_packet header;
	u32 screen;
	u32 user; // (as auth has them)
	char name[32]; // (ended by a 0)
} graphics_enter;

// (GRAPHICS_LEAVE) the console has the screen again. Nothing says when any keys and buttons that are held are let go
typedef struct graphics_leave_s {
	graphics_packet header;
	u32 screen;
} graphics_leave;

// (GRAPHICS_KEY, GRAPHICS_POINTER) a key or a mouse was used. A seat is a keyboard and mouse that someone uses together:
// each has a pointer, and a window that its keys are for. (For now they're all seat 1)
typedef struct graphics_key_s {
	graphics_packet header;
	u32 screen;
	u32 seat;
	console_keypress key;
} graphics_key;
typedef struct graphics_pointer_s {
	graphics_packet header;
	u32 screen;
	u32 seat;
	console_pointer pointer;
} graphics_pointer;

// ---- Between GE and a screen's driver ----
#define GRAPHICS_STRIP 0x6E20
#define GRAPHICS_SHOW 0x6E21

// The memory that they share is strips of the screen, from the top, each with this many bytes. (That's the most that every
// kernel can share at once.) A strip has as many whole rows as fit, and a pixel is a draw_colour
#define GRAPHICS_STRIP_SIZE 0x200000
#define GRAPHICS_STRIP_ROWS(WIDTH) (GRAPHICS_STRIP_SIZE / ((WIDTH) * 4))
#define GRAPHICS_STRIPS(WIDTH, HEIGHT) (((HEIGHT) + GRAPHICS_STRIP_ROWS(WIDTH) - 1) / GRAPHICS_STRIP_ROWS(WIDTH))

// (GRAPHICS_STRIP) GE has made one of them
typedef struct graphics_strip_s {
	graphics_packet header;
	u32 strip; // which (from 0)
	cap_id cap; // the driver's end of it (from ipmm_create)
} graphics_strip;

typedef struct graphics_rect_s {
	u16 x, y, width, height;
} graphics_rect;
#define GRAPHICS_RECTS 16

// (GRAPHICS_SHOW) show what's in these parts now. The driver sends it back once it has, and GE doesn't draw until then
typedef struct graphics_show_s {
	graphics_packet header;
	u32 count;
	graphics_rect rect[GRAPHICS_RECTS];
} graphics_show_packet;

#endif
