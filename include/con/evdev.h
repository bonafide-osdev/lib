// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// Linux's numbers for the keys (its input-event-codes.h), by USB's: xw-multiplexer's protocol has those. They were a PC
// keyboard's scancodes, so they go along each row. Only one file of a program should have this, as it has all of them

#ifndef _CON_EVDEV_H
#define _CON_EVDEV_H

#include "con/keys.h"

static const u8 evdev_numbers[256] = {
	[KEY_ESCAPE] = 1,
	// q w e r ...
	[KEY_A + 'q' - 'a'] = 16, [KEY_A + 'w' - 'a'] = 17, [KEY_A + 'e' - 'a'] = 18, [KEY_A + 'r' - 'a'] = 19,
	[KEY_A + 't' - 'a'] = 20, [KEY_A + 'y' - 'a'] = 21, [KEY_A + 'u' - 'a'] = 22, [KEY_A + 'i' - 'a'] = 23,
	[KEY_A + 'o' - 'a'] = 24, [KEY_A + 'p' - 'a'] = 25,
	[KEY_A + 'a' - 'a'] = 30, [KEY_A + 's' - 'a'] = 31, [KEY_A + 'd' - 'a'] = 32, [KEY_A + 'f' - 'a'] = 33,
	[KEY_A + 'g' - 'a'] = 34, [KEY_A + 'h' - 'a'] = 35, [KEY_A + 'j' - 'a'] = 36, [KEY_A + 'k' - 'a'] = 37,
	[KEY_A + 'l' - 'a'] = 38,
	[KEY_A + 'z' - 'a'] = 44, [KEY_A + 'x' - 'a'] = 45, [KEY_A + 'c' - 'a'] = 46, [KEY_A + 'v' - 'a'] = 47,
	[KEY_A + 'b' - 'a'] = 48, [KEY_A + 'n' - 'a'] = 49, [KEY_A + 'm' - 'a'] = 50,
	// 1 to 9, and 0
	[KEY_1] = 2, [KEY_1 + 1] = 3, [KEY_1 + 2] = 4, [KEY_1 + 3] = 5, [KEY_1 + 4] = 6,
	[KEY_1 + 5] = 7, [KEY_1 + 6] = 8, [KEY_1 + 7] = 9, [KEY_1 + 8] = 10, [KEY_1 + 9] = 11,
	[KEY_MINUS] = 12, [KEY_EQUALS] = 13, [KEY_BACKSPACE] = 14, [KEY_TAB] = 15,
	[KEY_LEFT_BRACKET] = 26, [KEY_RIGHT_BRACKET] = 27, [KEY_ENTER] = 28,
	[KEY_SEMICOLON] = 39, [KEY_QUOTE] = 40, [KEY_BACKQUOTE] = 41, [KEY_BACKSLASH] = 43,
	[KEY_BACKSLASH + 1] = 43, // (where other countries have it)
	[KEY_COMMA] = 51, [KEY_DOT] = 52, [KEY_SLASH] = 53, [KEY_SPACE] = 57, [KEY_CAPS_LOCK] = 58,
	[KEY_F1] = 59, [KEY_F1 + 1] = 60, [KEY_F1 + 2] = 61, [KEY_F1 + 3] = 62, [KEY_F1 + 4] = 63, [KEY_F1 + 5] = 64,
	[KEY_F1 + 6] = 65, [KEY_F1 + 7] = 66, [KEY_F1 + 8] = 67, [KEY_F1 + 9] = 68, [KEY_F1 + 10] = 87, [KEY_F1 + 11] = 88,
	[KEY_PRINT_SCREEN] = 99, [KEY_SCROLL_LOCK] = 70, [KEY_PAUSE] = 119,
	[KEY_INSERT] = 110, [KEY_HOME] = 102, [KEY_PAGE_UP] = 104, [KEY_DELETE] = 111, [KEY_END] = 107, [KEY_PAGE_DOWN] = 109,
	[KEY_RIGHT] = 106, [KEY_LEFT] = 105, [KEY_DOWN] = 108, [KEY_UP] = 103,
	[KEY_NUM_LOCK] = 69, [KEYPAD_SLASH] = 98, [KEYPAD_STAR] = 55, [KEYPAD_MINUS] = 74, [KEYPAD_PLUS] = 78, [KEYPAD_ENTER] = 96,
	[KEYPAD_1] = 79, [KEYPAD_1 + 1] = 80, [KEYPAD_1 + 2] = 81, [KEYPAD_1 + 3] = 75, [KEYPAD_1 + 4] = 76,
	[KEYPAD_1 + 5] = 77, [KEYPAD_1 + 6] = 71, [KEYPAD_1 + 7] = 72, [KEYPAD_1 + 8] = 73, [KEYPAD_1 + 9] = 82,
	[KEYPAD_DOT] = 83, [KEY_OTHER_BACKSLASH] = 86, [KEY_MENU] = 127,
	[KEY_MUTE] = 113, [KEY_VOLUME_UP] = 115, [KEY_VOLUME_DOWN] = 114,
	[KEY_LEFT_CTRL] = 29, [KEY_LEFT_SHIFT] = 42, [KEY_LEFT_ALT] = 56, [KEY_LEFT_SUPER] = 125,
	[KEY_RIGHT_CTRL] = 97, [KEY_RIGHT_SHIFT] = 54, [KEY_RIGHT_ALT] = 100, [KEY_RIGHT_SUPER] = 126,
};

#endif
