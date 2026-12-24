#ifndef _CONSOLE_H
#define _CONSOLE_H

#include "sys/types.h"

typedef struct console_s {
	u64 id;
} console;

#define CONSOLE_DRAW 0xCD1
#define CONSOLE_APPEND 0xCA1
#define CONSOLE_MODE 0xC81
#define CONSOLE_IDENT_OUTPUT 0xC10
#define CONSOLE_IDENT_INPUT 0xC11
#define CONSOLE_KEYPRESS 0xC69
#define CONSOLE_CREATE_US 0xCC5
#define CONSOLE_OUTPUT_US 0xC05
#define CONSOLE_GET_INPUT_US 0xC615
#define CONSOLE_DESTROY_US 0xCDE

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

// A screen is either only drawn on, or printed to (and it can be drawn on too)
typedef enum { console_nnone, console_draw, console_append } console_mode;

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

// (CONSOLE_IDENT_OUTPUT, CONSOLE_IDENT_INPUT) a driver tells the console about a
// screen, or a keyboard. The console sends it back with its id
typedef struct console_ident_s {
	console_packet header;
	u32 conid; // from the console
	u32 drivid; // the driver's id for it
} console_ident;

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

// (CONSOLE_KEYPRESS) a key was pressed on a keyboard
typedef struct console_keypress_s {
	console_packet header;
	u32 id; // from the console
	u32 keymasks; // CONSOLE_KP_*
	u8 scancode;
	u8 value; // its char, or a CONSOLE_KEY_*
	u8 pad[2];
} console_keypress;

// Programs in user-space (US) have consoles of their own. libcon's con/con.h is for
// these

// (CONSOLE_CREATE_US) a program wants a new console. It's for the user that the
// program was (for auth) when it got its cap for the console
typedef struct console_create_s {
	console_packet header;
	u32 width;
	u32 height;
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

#endif
