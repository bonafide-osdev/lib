// SPDX-FileCopyrightText: 2026-2027 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// What the graphics engine (GE), the console, a screen's driver and a session say to each other.
// The console has the screens, keyboards and mice, and lends them to GE when someone wants their windows. GE shares some
// memory with the screen's driver, draws in that, and says which parts to show. So GE doesn't need any right to use hardware

#ifndef _GRAPHICS_ENGINE_H
#define _GRAPHICS_ENGINE_H

#include "sys/types.h"
#include "sys/cap.h"
#include "console/console.h"

// (for auth_get_service.) If the system uses this, it's the console. If it's a user, it's one of their sessions
#define GRAPHICS_SERVICE "graphics-engine"

// What every one of these starts with
typedef struct graphics_packet_s {
	u32 type;
	u32 data_length; // how much there is after this header
} graphics_packet;

// ---- From the console to GE. (There are no answers, but GE says when it locks a screen, or someone logs in) ----
#define GRAPHICS_SCREEN 0x6E10
#define GRAPHICS_ENTER 0x6E11
#define GRAPHICS_LEAVE 0x6E12
#define GRAPHICS_KEY 0x6E13
#define GRAPHICS_POINTER 0x6E14
#define GRAPHICS_SEAT 0x6E15
#define GRAPHICS_LOCK 0x6E16
#define GRAPHICS_LOCKED 0x6E17
#define GRAPHICS_LOGIN 0x6E18
#define GRAPHICS_JOINED 0x6E19

// (GRAPHICS_SCREEN) there's a screen, and a cap to talk to its driver with is sent with this. If GE knew one with this id,
// its driver has been started again
typedef struct graphics_screen_s {
	graphics_packet header;
	u32 screen; // the console's id for it
	u32 width;
	u32 height;
} graphics_screen;

// (GRAPHICS_ENTER) this user's windows are what the screen shows now, and keys and the mouse are for them. If the user is 0, nobody
// has logged in: GE asks for a name and a password (see GRAPHICS_LOGIN), and the name here is the last one's that did
typedef struct graphics_enter_s {
	graphics_packet header;
	u32 screen;
	u32 user; // (as auth has them)
	char name[32]; // (ended by a 0)
	u32 locked; // it was, so they have to give their password first
} graphics_enter;

// (GRAPHICS_LEAVE) the console has the screen again. Nothing says when any keys and buttons that are held are let go
typedef struct graphics_leave_s {
	graphics_packet header;
	u32 screen;
} graphics_leave;

// (GRAPHICS_KEY, GRAPHICS_POINTER) a key or a mouse was used. A seat is a keyboard and mouse that someone uses together:
// each has a pointer, and a window that its keys are for. Every one is in seat 1 until someone asks for another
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

// (GRAPHICS_SEAT) there's another seat, or there isn't
typedef struct graphics_seat_s {
	graphics_packet header;
	u32 screen;
	u32 seat;
	enum {
		GRAPHICS_SEAT_WAITING, // it has a keyboard. The next mouse that's clicked is its too (until then they're all others')
		GRAPHICS_SEAT_READY, // and that's happened
		GRAPHICS_SEAT_GONE, // what it had is seat 1's again
	} state;
} graphics_seat;

// (GRAPHICS_LOCK) lock what this user has, at every screen
typedef struct graphics_lock_s {
	graphics_packet header;
	u32 user;
} graphics_lock;

// (GRAPHICS_LOCKED) GE says that a screen is locked for the user that the console said is looking at it (nobody used it for too
// long, or they asked), or that they've given their password. The console can't let anyone have the rest of what's theirs until then
typedef struct graphics_locked_s {
	graphics_packet header;
	u32 screen;
	u32 locked;
} graphics_locked;

// (GRAPHICS_LOGIN) GE says that someone has logged in at a screen that nobody was, and is seeing their windows. If the user is 0,
// whoever was has logged out instead, and GE asks who's next
typedef struct graphics_login_s {
	graphics_packet header;
	u32 screen;
	u32 user;
	char name[32]; // (ended by a 0)
} graphics_login;

// (GRAPHICS_JOINED) what there is to use this screen with: nothing does anything until someone has said that it's for the screen
typedef struct graphics_joined_s {
	graphics_packet header;
	u32 screen;
	u32 what; // GRAPHICS_HAS_*
} graphics_joined;
#define GRAPHICS_HAS_KEYBOARD 1
#define GRAPHICS_HAS_MOUSE 2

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

// ---- Between GE and a session ----
// A session is some programs' windows, which are shown on any screen that its user is looking at. What they say to each
// other is xw-multiplexer's protocol (GE has it, in xwm.h): it's one long stream of bytes each way, in as many of these
// packets as it takes
#define GRAPHICS_DATA 0x6E30
#define GRAPHICS_TAKEN 0x6E31

#define GRAPHICS_DATA_MAX 4096 // the most that one can have
#define GRAPHICS_DATA_WAITING 3 // how many can be sent before the other end says that it's taken one

// (GRAPHICS_DATA) the next bytes
typedef struct graphics_data_s {
	graphics_packet header;
	u8 data[]; // (data_length is how much there is)
} graphics_data;

// (GRAPHICS_TAKEN) one of those has been dealt with. This is only a graphics_packet

// ---- Shared memory ----
// Whoever sends pixels (a session to GE, or a program to its session) can ask to put them in memory that both have, which is a
// lot faster than having them in messages. It's in a few slots, so that there can be something in each packet that hasn't been
// taken yet: they're used in turn. Everything works without this, and there might not be any (NPM can't move a program that
// shares memory). Whoever gets the pixels makes it, as they mightn't trust the other to say which memory it is
#define GRAPHICS_SHARE 0x6E32
#define GRAPHICS_SHARED 0x6E33
#define GRAPHICS_DATA_SHARED 0x6E34

#define GRAPHICS_SLOT_SIZE 0x20000
#define GRAPHICS_SLOTS 3 // (GRAPHICS_DATA_WAITING, and SESSION_WAITING)

// (GRAPHICS_SHARE) can we ? This is only a graphics_packet. It can be asked once, and the answer isn't a GRAPHICS_TAKEN
// (GRAPHICS_SHARED) the answer
typedef struct graphics_shared_s {
	graphics_packet header;
	cap_id cap; // (0: no)
} graphics_shared;

// (GRAPHICS_DATA_SHARED) what a GRAPHICS_DATA says, but it's in a slot. That's used again after the GRAPHICS_TAKEN for this
typedef struct graphics_data_shared_s {
	graphics_packet header;
	u32 slot;
	u32 length;
} graphics_data_shared;

#ifdef __cplusplus
extern "C" {
#endif

// Someone asked: make it, and answer. cap is ours, to destroy when they're gone. Returns where it is (NULL: no). They can
// change what's there at any time, so anything that has to be checked has to be copied first
const u8 *graphics_share(cap_id with, cap_id *cap);
// And where it is from the answer (NULL: no)
u8 *graphics_shared_memory(const graphics_shared *answer);

#ifdef __cplusplus
}
#endif

#endif
