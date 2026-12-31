// this is the header file for LibCon
// all the functions should be prefixed con_

#ifndef _CON_H
#define _CON_H

#include "sys/types.h"
#include "console/console.h"
#include "thing/thing.h"

typedef struct con_s {
	console conid; // id assigned by console
	size_2d size;
} con;

// Get a cap for the console. (con_create does it. The program has to have become a
// user before it: see auth/auth.h)
bool con_get_console_cap(void);
// Lock every screen that this program's user is looking at (after that)
bool con_lock(void);

// A new console, that the program's user can go to. NULL: there can't be one.
// (Another thread that's waiting for any message could get the answer to this)
con *con_create(const char *name, size_2d size);
// The console goes, and c is freed. (They all go when the program ends too)
bool con_destroy(con *c);

// A thing for it (see thing/thing.h). Closing that is con_destroy. NULL: no memory
thing *con_to_thing(con *c);

// Print after what's already there: some text, or one character
bool con_writes_s(const con *c, const char *data, size_t length);
bool con_write_s(const con *c, char data);
// Print at a place, whatever's there already (up to CONSOLE_MAX_OUTPUT chars). It goes
// on to the next row at the end of one, but nothing's moved up at the last one. This
// doesn't change where con_writes_s is
bool con_write_b(const con *c, const char *data, size_t length, size_2d pos);
// The next key that was pressed. false: there isn't one.
// (Another thread that's waiting for any message could get the answer to this)
typedef struct con_key_s {
	u8 value; // its char, or a CONSOLE_KEY_* (see console/console.h)
	u8 scancode;
	u32 keymasks; // what else was pressed: CONSOLE_KP_*
} con_key;
bool con_read_key(const con *c, con_key *key);
// The next char that was typed (keys that don't have one are missed, and ctrl-a to ctrl-z are 1 to 26).
// -1: there isn't one
int con_read_s(const con *c);

#endif
