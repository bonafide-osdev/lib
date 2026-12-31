#ifndef _CONSOLE_H
#define _CONSOLE_H

#include "sys/types.h"
#include "sys/cap.h"

typedef struct console_s {
	u64 id;
} console;

#define CONSOLE_DRAW 0xCD1
#define CONSOLE_APPEND 0xCA1
#define CONSOLE_MODE 0xC81
#define CONSOLE_IDENT_OUTPUT 0xC10
#define CONSOLE_IDENT_INPUT 0xC11
#define CONSOLE_IDENT_POINTER 0xC12
#define CONSOLE_SCREEN_SIZE 0xC13
#define CONSOLE_SCREEN_LEND 0xC1E
#define CONSOLE_KEYPRESS 0xC69
#define CONSOLE_POINTER 0xC6A
#define CONSOLE_CREATE_US 0xCC5
#define CONSOLE_OUTPUT_US 0xC05
#define CONSOLE_GET_INPUT_US 0xC615
#define CONSOLE_DESTROY_US 0xCDE
#define CONSOLE_LOCK_US 0xC10C // (a console_packet) lock every screen that this program's user is looking at. There's no answer

// What every packet between the console and its drivers starts with
typedef struct console_p_s {
	u32 type;
	u32 data_length; // how much there is after this header
} console_packet;

typedef enum { console_none, console_text, console_cls, console_colour } console_draw_type;

// (CONSOLE_DRAW) the console tells a screen's driver to draw something
typedef struct console_draw_instruct_s {
	console_packet header;
	u32 cdt; // what (a console_draw_type)
	u16 x; // where
	u16 y;
	u8 fgcolor; // (these are the PC's 16 colours)
	u8 bgcolor;
	u16 len; // how much text there is
	char data[]; // console_text's (there's no 0 at the end)
} console_draw_instruct;

// A screen is either only drawn on, or printed to (and it can be drawn on too). Or it shows what the graphics engine has
// drawn (see graphics/engine.h)
typedef enum { console_nnone, console_draw, console_append, console_windows } console_mode;

// (CONSOLE_MODE) the console says which. This clears the screen
typedef struct console_mode_switch_s {
	console_packet header;
	u32 to; // (a console_mode)
} console_mode_switch;

// (CONSOLE_APPEND) print this after what's already there
typedef struct console_append_s {
	console_packet header;
	char data[]; // (there's no 0 at the end: data_length is how much there is)
} console_append_mesg;

// (CONSOLE_IDENT_OUTPUT, CONSOLE_IDENT_INPUT, CONSOLE_IDENT_POINTER) a driver tells the
// console about a screen, a keyboard, or a mouse. The console sends it back with its id
typedef struct console_ident_s {
	console_packet header;
	u32 conid; // from the console
	u32 drivid; // the driver's id for it
} console_ident;

// (CONSOLE_SCREEN_SIZE) a screen's driver can show pixels too, and has this many
typedef struct console_screen_size_s {
	console_packet header;
	u32 id; // from the console
	u32 width;
	u32 height;
} console_screen_size;

// (CONSOLE_SCREEN_LEND) the console tells that driver that the graphics engine can draw on it, while it's in that mode
typedef struct console_screen_lend_s {
	console_packet header;
	cap_id cap; // to talk to the engine with
} console_screen_lend;

// What else was pressed at the time
#define CONSOLE_KP_SHIFT 0x01
#define CONSOLE_KP_CTRL 0x02
#define CONSOLE_KP_ALT 0x04
#define CONSOLE_KP_SUPER 0x08
#define CONSOLE_KP_NUM_LOCK 0x10
#define CONSOLE_KP_CAPS_LOCK 0x20

// A key's value is its char, or one of these if it doesn't have one
enum {
	CONSOLE_KEY_DELETE = 0x7F,
	CONSOLE_KEY_F1 = 0x80, // (and the rest are after it, up to F12)
	CONSOLE_KEY_F12 = 0x8B,
	CONSOLE_KEY_UP = 0x90,
	CONSOLE_KEY_DOWN,
	CONSOLE_KEY_LEFT,
	CONSOLE_KEY_RIGHT,
	CONSOLE_KEY_HOME,
	CONSOLE_KEY_END,
	CONSOLE_KEY_PAGE_UP,
	CONSOLE_KEY_PAGE_DOWN,
	CONSOLE_KEY_INSERT,
};

// A key that's held is pressed again and again, until it's let go
enum { CONSOLE_KEY_PRESSED = 0, CONSOLE_KEY_AGAIN, CONSOLE_KEY_RELEASED };

// (CONSOLE_KEYPRESS) a key was pressed on a keyboard, or let go. That's any of them: shift
// and the locks too
typedef struct console_keypress_s {
	console_packet header;
	u32 id; // from the console
	u32 keymasks; // CONSOLE_KP_*
	u8 scancode; // (0 if its keyboard doesn't have those)
	u8 value; // its char, or a CONSOLE_KEY_*. 0: it doesn't have one, or it was let go
	u8 key; // which one it is, whatever's printed on it: USB's number for it (see con/keys.h)
	u8 state; // CONSOLE_KEY_PRESSED, ...
} console_keypress;

// (CONSOLE_POINTER) a mouse was moved, or its buttons or wheel were used
typedef struct console_pointer_s {
	console_packet header;
	u32 id; // from the console
	u32 buttons; // all that are pressed now. (a bit for each: left, right, middle, and then any others)
	s32 x, y; // how far it's moved since the last one: to the right, and down
	s32 wheel, sideways; // how far its wheel was turned: away from the user, and to the right
} console_pointer;
#define CONSOLE_WHEEL_NOTCH 120 // (what one notch is. Some wheels can do less than one)

// Programs in user-space (US) have consoles of their own. libcon's con/con.h is for
// these

// (CONSOLE_CREATE_US) a program wants a new console. It's for the user that the
// program was (for auth) when it got its cap for the console
typedef struct console_create_s {
	console_packet header;
	u32 width;
	u32 height;
	u64 place; // where someone wants to see it (see CONSOLE_VIEW_US. 0: nowhere)
	char name[]; // for listing. (there's no 0 at the end)
} console_create;

// (CONSOLE_CREATE_US) the answer
typedef struct console_create_ack_s {
	console_packet header;
	console id; // for everything else about it. 0: it couldn't be made
	u32 width; // how big it really is
	u32 height;
} console_create_ack;

// A program prints after what's already there, or at a place
typedef enum { console_output_stream, console_output_block } console_output_mode;

// (CONSOLE_OUTPUT_US) a program prints on one of its consoles. (There's no answer)
typedef struct console_output_s {
	console_packet header;
	console id;
	u32 mode; // (a console_output_mode)
	u32 x; // where (console_output_block)
	u32 y;
	char data[]; // (there's no 0 at the end)
} console_output;

// (CONSOLE_GET_INPUT_US) a program wants the next key that was pressed on one of its
// consoles. There's always an answer, once there's a key
typedef struct console_get_input_s {
	console_packet header;
	console id;
	u32 poll; // 1: answer now, even if there isn't one
	u32 pad;
} console_get_input;

// (CONSOLE_GET_INPUT_US) the answer
typedef struct console_input_s {
	console_packet header;
	console id;
	u32 valid; // is there a key ?
	u32 keymasks; // CONSOLE_KP_*
	u8 scancode;
	u8 value; // its char, or a CONSOLE_KEY_*
	u8 pad[6];
} console_input;

// (CONSOLE_DESTROY_US) a program doesn't want one of its consoles any more. (There's no
// answer)
typedef struct console_destroy_s {
	console_packet header;
	console id;
} console_destroy;

#define CONSOLE_MAX_OUTPUT 2048 // the most data that one can have

// A program can also show its user's consoles somewhere else, such as in a window. It makes a place for one, and the next
// that's created for that place is shown there. libcon asks for the one that's in this environment variable (in hex), so
// it's for a program that was started with that
#define CONSOLE_PLACE "CONSOLE_PLACE"

#define CONSOLE_VIEW_US 0xC1E3
#define CONSOLE_VIEW_KEY_US 0xC1E4
#define CONSOLE_VIEW_BACK_US 0xC1E5
#define CONSOLE_VIEW_TYPE_US 0xC1E6
#define CONSOLE_VIEW_SIZE_US 0xC1E7

// (CONSOLE_VIEW_US) a program wants to know what's in one of its places, once that isn't what it was last told. (So it asks
// again after each answer, once it's shown that, and always gets the latest)
typedef struct console_view_s {
	console_packet header;
	u64 place; // 0: it wants a new one. (That's answered now)
} console_view;

// (CONSOLE_VIEW_US) the answer
typedef struct console_view_answer_s {
	console_packet header;
	u64 place; // (0: it couldn't be made)
	u32 width, height; // the console's. (0: there isn't one there now)
	u32 cursor_x, cursor_y; // (cursor_x is width if the row's full)
	u32 back; // how many rows back from the latest this is (see CONSOLE_VIEW_BACK_US)
	u32 most; // and how many it could be
	u32 row, rows; // which are in this. If that isn't all of them, the rest are in the next answers
	char name[64]; // (ended by a 0)
	char text[]; // rows * width
} console_view_answer;
#define CONSOLE_VIEW_TEXT 8192 // the most text in one

// (CONSOLE_VIEW_BACK_US) show what was there before. It's the same rows until this says otherwise or a key's typed, even if
// more is printed. (There's no answer to this, but there will be one to CONSOLE_VIEW_US)
typedef struct console_view_back_s {
	console_packet header;
	u64 place;
	s32 rows; // how much further back (or forward, if it's less than 0. As far as there is, if that's too many)
	u32 pad;
} console_view_back;

// (CONSOLE_VIEW_TYPE_US) type all of this, as if each was a key. The program gets them as fast as it asks, after whatever
// else is waiting. (There's no answer. Ctrl-C forgets the rest of it)
typedef struct console_view_type_s {
	console_packet header;
	u64 place;
	char text[]; // (there's no 0 at the end. CONSOLE_MAX_OUTPUT at most)
} console_view_type;
#define CONSOLE_TYPE_WAITING 131072 // the most of it that can wait

// (CONSOLE_VIEW_SIZE_US) make the console that's there another size. What's been printed is put in lines of that width, and what's been
// drawn at a place stays there, if there's still room. (There's no answer to this, but there will be one to CONSOLE_VIEW_US)
typedef struct console_view_size_s {
	console_packet header;
	u64 place;
	u32 width, height; // (CONSOLE_SIZE_MAX at most)
} console_view_size;
#define CONSOLE_SIZE_MAX 400 // (for any console, in either direction)

// (CONSOLE_VIEW_KEY_US) a key was pressed there. (There's no answer)
typedef struct console_view_key_s {
	console_packet header;
	u64 place;
	u32 keymasks; // CONSOLE_KP_*
	u8 value; // its char, or a CONSOLE_KEY_*
	u8 pad[3];
} console_view_key;

#endif
