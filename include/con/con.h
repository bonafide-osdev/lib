// this is the header file for LibCon
// all the functions should be prefixed con_

#ifndef _CON_H
#define _CON_H

#include "sys/types.h"
#include "console/console.h"

typedef struct con_s {
	console conid; // id assigned by console
	size_2d size;
} con;

// Get a cap for the console. (con_create does it. The program has to have become a
// user before it: see auth/auth.h)
bool con_get_console_cap(void);

// A new console, that the program's user can go to. NULL: there can't be one.
// (Another thread that's waiting for any message could get the answer to this)
con *con_create(const char *name, size_2d size);

// Print after what's already there: some text, or one character
bool con_writes_s(const con *c, const char *data, size_t length);
bool con_write_s(const con *c, char data);
// The next key that was pressed (its char). -1: there isn't one.
// (Another thread that's waiting for any message could get the answer to this)
int con_read_s(const con *c);

#endif
