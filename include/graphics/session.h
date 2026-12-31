// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// What a program and its user's session say to each other. A session has all of a user's windows, and a copy of what's in
// each, whether or not any screen shows it. (Programs should use libge for this: see graphics/ge.h.)
// There are no caps or memory in any of these, so either could be on another machine. (But for SESSION_DRAW_SHARED, which
// isn't needed: it's only faster)

#ifndef _GRAPHICS_SESSION_H
#define _GRAPHICS_SESSION_H

#include "graphics/engine.h"

#define SESSION_SERVICE "session" // (for auth_get_service. It's only there if one of the user's programs has started it)
#define SESSION_VERSION 1

// Each of these is a whole packet. All but SESSION_HELLO and SESSION_VIEW are answered with a GRAPHICS_TAKEN once they've
// been dealt with, so that neither end has too much waiting
#define SESSION_WAITING 3 // how many a program can send before one of those
#define SESSION_EVENTS_WAITING 32 // and a session
#define SESSION_PIXELS 1024 // the most that a SESSION_DRAW can have
#define SESSION_SIZE_MAX 8192 // the widest and highest that a window can be

// ---- From a program ----
#define SESSION_HELLO 0x6E40
#define SESSION_VIEW 0x6E41
#define SESSION_WINDOW 0x6E42
#define SESSION_TITLE 0x6E43
#define SESSION_SIZE 0x6E44
#define SESSION_LIMITS 0x6E45
#define SESSION_DRAW 0x6E46
#define SESSION_FILL 0x6E47
#define SESSION_SHOW 0x6E48
#define SESSION_CLOSE 0x6E49
#define SESSION_COPY 0x6E4A
#define SESSION_PASTE 0x6E4B
#define SESSION_DRAW_SHARED 0x6E4C
#define SESSION_FULL 0x6E4D

// (SESSION_HELLO) the first thing that a program says, and the session's answer
typedef struct session_hello_s {
	graphics_packet header;
	u32 version; // (the answer's is 0 if it can't have windows, as nothing would show them)
	u32 width, height; // (the answer) how large the screen is
} session_hello;

// (SESSION_VIEW) or it isn't a program with windows, but shows the session's on another screen. This is only a
// graphics_packet, and everything after it is GRAPHICS_DATA and GRAPHICS_TAKEN, as between a session and the graphics engine

// (SESSION_WINDOW) make a window. Nobody sees it until the first SESSION_SHOW
typedef struct session_window_s {
	graphics_packet header;
	u32 window; // the program's number for it, which it uses from then on
	u32 width, height;
	char title[64]; // (ended by a 0)
} session_window;

// (SESSION_TITLE)
typedef struct session_title_s {
	graphics_packet header;
	u32 window;
	char title[64];
} session_title;

// (SESSION_SIZE) it's another size now, and there's nothing in it
typedef struct session_size_s {
	graphics_packet header;
	u32 window;
	u32 width, height;
} session_size;

// (SESSION_LIMITS) what sizes it can be (0: any)
typedef struct session_limits_s {
	graphics_packet header;
	u32 window;
	u32 least_width, least_height, most_width, most_height;
} session_limits;

// (SESSION_FULL) it's to have all of the screen, or not any more. (SESSION_EVENT_SIZE says how large that is)
typedef struct session_full_s {
	graphics_packet header;
	u32 window;
	u32 full;
} session_full;

// (SESSION_DRAW, SESSION_FILL) what's in a rectangle of it: each pixel (a draw_colour, a row at a time), or all of them
typedef struct session_draw_s {
	graphics_packet header;
	u32 window;
	u16 x, y, width, height;
	u32 pixels[]; // (SESSION_FILL has one)
} session_draw;

// (SESSION_DRAW_SHARED) a SESSION_DRAW whose pixels are in one of the slots of memory that both have. (See GRAPHICS_SHARE,
// which is how to get that, in graphics/engine.h)
#define SESSION_PIXELS_SHARED (GRAPHICS_SLOT_SIZE / 4) // the most that it can have
typedef struct session_draw_shared_s {
	graphics_packet header;
	u32 window;
	u16 x, y, width, height;
	u32 slot;
} session_draw_shared;

// (SESSION_SHOW) all that was drawn since the last one is shown now
// (SESSION_CLOSE) the window's gone
typedef struct session_about_s {
	graphics_packet header;
	u32 window;
} session_about;

// The session keeps the last text that was copied in any of its windows. Only a program that has the keyboard can change it,
// or see it. (So one that's in the background can't watch what's copied)
#define SESSION_TEXT 4096 // the most of it in one packet
#define SESSION_COPY_MAX 65536 // and altogether

// (SESSION_COPY) some of the text that's to be kept instead: they're in order, and it's copied once they've all come.
// (SESSION_PASTED) and some of what is kept, from a session
typedef struct session_text_s {
	graphics_packet header;
	u32 number; // (SESSION_PASTED) which copy this is of: it's another number once something else has been copied
	u32 total; // how much text there is
	u32 at; // where this is in it
	char text[]; // (there's no 0 at the end)
} session_text;

// (SESSION_PASTE) what's the text from here on ? The answer's a SESSION_PASTED (as well as the GRAPHICS_TAKEN). It has
// nothing in it if there's no more, or if this program can't see it now
typedef struct session_paste_s {
	graphics_packet header;
	u32 at;
} session_paste;

// ---- From a session ----
#define SESSION_EVENT 0x6E50
#define SESSION_PASTED 0x6E51

// (SESSION_EVENT) something happened to a window
typedef struct session_event_s {
	graphics_packet header;
	u32 window;
	u32 what; // SESSION_EVENT_*
	u32 number;
	u32 pressed;
	s32 x, y;
	u32 modifiers; // SESSION_MODIFIER_*: which are held now
} session_event;

#define SESSION_EVENT_KEY 1 // number: which key (see con/keys.h). pressed: or it was let go, or SESSION_KEY_AGAIN
#define SESSION_KEY_AGAIN 2 // it's still held (this comes again and again, for the last one that was pressed)
#define SESSION_EVENT_MOVE 2 // the mouse is at x, y in it now
#define SESSION_EVENT_GONE 3 // the mouse isn't in it now
#define SESSION_EVENT_BUTTON 4 // number: which button (0: left, 1: right, 2: middle, and then any others). pressed
#define SESSION_EVENT_WHEEL 5 // x: how far to the right, y: how far down. (CONSOLE_WHEEL_NOTCH is one notch)
#define SESSION_EVENT_SIZE 6 // someone wants it to be x by y. (The program does that with SESSION_SIZE, or doesn't.)
                             // pressed: it has all of the screen
#define SESSION_EVENT_CLOSE 7 // someone wants it to be closed. (And that's with SESSION_CLOSE)
#define SESSION_EVENT_KEYBOARD 8 // pressed: keys are for it now, or they aren't any more

#define SESSION_MODIFIER_SHIFT 1
#define SESSION_MODIFIER_CTRL 2
#define SESSION_MODIFIER_ALT 4
#define SESSION_MODIFIER_SUPER 8
#define SESSION_MODIFIER_CAPS_LOCK 16
#define SESSION_MODIFIER_NUM_LOCK 32

#endif
