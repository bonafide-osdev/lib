#ifndef _CONSOLE_H
#define _CONSOLE_H

#include "sys/types.h"

typedef struct console_s {
	u64 id;
} console;

#define CONSOLE_DRAW 0xCD1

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

#endif
