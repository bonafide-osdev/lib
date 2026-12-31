// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// this is the header file for libge, which gives programs windows
// all the functions should be prefixed ge_

// A program has a picture for each window, draws in it (with libdraw, or by itself), and says what it changed. Then it waits
// for something to happen. All of these are for one thread of a program to use

#ifndef _GE_H
#define _GE_H

#include "sys/types.h"
#include "draw/draw.h"
#include "graphics/session.h"

typedef struct ge_window_s {
	struct ge_window_s *next; // (libge's)
	u32 number; // (this is too)
	draw_picture picture; // what's in it. Only ge_size changes which memory this is
	void *data; // whatever the program wants
} ge_window;

// Join the user's session, or start it if there isn't one. auth_init_connect has to be first. false: there's nothing here that
// shows windows (or there's no memory for it)
bool ge_open(void);
// How large the screen is
void ge_screen(u32 *width, u32 *height);
// A new cap for the session, starting it if there isn't one. (ge_open does this too. It's for programs that say
// SESSION_VIEW.) Its id is CAP_ALL if it can't
cap_id ge_find_session(void);

// Make a window. It's all black, and isn't seen until the first ge_show. NULL: there's no memory for it, or it's too large
ge_window *ge_window_new(const char *title, u32 width, u32 height);
void ge_window_free(ge_window *w);
void ge_title(ge_window *w, const char *title);
// Have another size (as GE_SIZE asks, or not). It's all black then. false: it's still the old one
bool ge_size(ge_window *w, u32 width, u32 height);
// Which sizes it can have (0: any)
void ge_limits(ge_window *w, u32 least_width, u32 least_height, u32 most_width, u32 most_height);
// Have all of the screen (or not any more): a GE_SIZE says how large that is, if there's a screen to have. Someone can do this to any
// window too, with alt and F11
void ge_full(ge_window *w, bool full);
// This part of its picture has changed
void ge_changed(ge_window *w, int x, int y, int width, int height);
// All that has is to be seen now
void ge_show(ge_window *w);

typedef struct ge_event_s {
	enum {
		GE_KEY, // key was pressed (or let go, or is still held)
		GE_MOVE, // the mouse is at x, y in it. (These can be outside of it, while a button's held)
		GE_GONE, // the mouse isn't in it now
		GE_BUTTON, // button was pressed (or let go), at x, y
		GE_WHEEL, // it was turned by x to the right and y down. (CONSOLE_WHEEL_NOTCH is one notch)
		GE_SIZE, // someone wants it to be x by y: see ge_size. (pressed: that's all of the screen)
		GE_CLOSE, // someone wants it closed
		GE_KEYBOARD, // pressed: keys are for it now, or they aren't any more
		GE_OTHER, // ge_others' function was given something
	} type;
	ge_window *window;
	u8 key; // (see con/keys.h)
	char character; // what that types, on a US keyboard (0: nothing, or it was let go)
	u8 button; // (0: left, 1: right, 2: middle)
	bool pressed;
	bool again; // (GE_KEY: pressed is set too)
	int x, y;
	u32 modifiers; // SESSION_MODIFIER_*
} ge_event;

// Wait for the next thing to happen. false: the session has gone, and all of the windows with it
bool ge_wait(ge_event *event);

// Copy some text, for any of the user's windows. (Only while one of ours has the keyboard, and SESSION_COPY_MAX at most.)
// false: it's too long
bool ge_copy(const char *text, size_t length);
// What was copied last, with a 0 at the end. (free it.) It's from any program, so it could have anything in it. NULL: nothing
// has been, or it can't be seen now
char *ge_paste(void);

// Have ge_wait listen to every other cap too, and give what they say to this. (A size of 0: the other end has gone.) No
// other thread can wait for a message then, as ge_wait could get it. false: no memory
bool ge_others(void (*other)(cap_id from, const void *message, size_t size));

#endif
