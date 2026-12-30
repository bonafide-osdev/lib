// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// Keys, by USB's numbers for them (the HID usage tables have them all). Every keyboard's driver says which key it was with
// these. These are where they are on a US keyboard, whatever's printed on them

#ifndef _CON_KEYS_H
#define _CON_KEYS_H

#include "sys/types.h"

enum {
	KEY_A = 0x04, // (up to z)
	KEY_C = KEY_A + 2,
	KEY_V = KEY_A + 21,
	KEY_1 = 0x1E, // (up to 9, and then 0)
	KEY_ENTER = 0x28,
	KEY_ESCAPE,
	KEY_BACKSPACE,
	KEY_TAB,
	KEY_SPACE,
	KEY_MINUS,
	KEY_EQUALS,
	KEY_LEFT_BRACKET,
	KEY_RIGHT_BRACKET,
	KEY_BACKSLASH,
	KEY_SEMICOLON = 0x33,
	KEY_QUOTE,
	KEY_BACKQUOTE,
	KEY_COMMA,
	KEY_DOT,
	KEY_SLASH,
	KEY_CAPS_LOCK,
	KEY_F1, // (up to F12)
	KEY_PRINT_SCREEN = 0x46,
	KEY_SCROLL_LOCK,
	KEY_PAUSE,
	KEY_INSERT,
	KEY_HOME,
	KEY_PAGE_UP,
	KEY_DELETE,
	KEY_END,
	KEY_PAGE_DOWN,
	KEY_RIGHT,
	KEY_LEFT,
	KEY_DOWN,
	KEY_UP,
	KEY_NUM_LOCK,
	KEYPAD_SLASH,
	KEYPAD_STAR,
	KEYPAD_MINUS,
	KEYPAD_PLUS,
	KEYPAD_ENTER,
	KEYPAD_1, // (up to 9, and then 0)
	KEYPAD_DOT = 0x63,
	KEY_OTHER_BACKSLASH, // (between shift and z, on some)
	KEY_MENU,
	KEY_MUTE = 0x7F,
	KEY_VOLUME_UP,
	KEY_VOLUME_DOWN,
	KEY_LEFT_CTRL = 0xE0,
	KEY_LEFT_SHIFT,
	KEY_LEFT_ALT,
	KEY_LEFT_SUPER, // (the logo)
	KEY_RIGHT_CTRL,
	KEY_RIGHT_SHIFT,
	KEY_RIGHT_ALT,
	KEY_RIGHT_SUPER,
};

// What's this key on a US keyboard, with these (CONSOLE_KP_*) ? Its char, or a CONSOLE_KEY_*. 0: it doesn't have a value.
// (This is in libcon)
u8 con_key_value(u8 key, u32 keymasks);
// What a key that's held does to the others: CONSOLE_KP_SHIFT, ... (0: nothing)
u32 con_key_mask(u8 key);

#endif
