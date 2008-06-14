// this is the header file for LibThing
// all the functions should be prefixed thing_

#ifndef _THING_H
#define _THING_H

#include "sys/types.h"

// Something that can be read from or written to: what makes one says how. Any of the
// functions can be NULL, if it can't do that. They're given the cookie
typedef struct thing_s {
	void *cookie;

	bool (*close)(void *cookie);

	// stream: after what was last read or written
	int (*stream_read)(void *cookie); // one char (-1: there isn't one)
	size_t (*stream_read_string)(void *cookie, void *data, size_t max);
	bool (*stream_write)(void *cookie, char data);
	bool (*stream_write_string)(void *cookie, const void *data, size_t length);

	// block: at a place
	size_t (*block_read)(void *cookie, void *data, size_t max, size_2d pos);
	bool (*block_write)(void *cookie, const void *data, size_t length, size_2d pos);
} thing;

// Close it, and free it
bool thing_close(thing *t);

// How much was read (up to max. There's no 0 after it). 0: there's nothing, or it can't
size_t thing_read_s(const thing *t, void *data, size_t max);
size_t thing_read_b(const thing *t, void *data, size_t max, size_2d pos);

// Write all of it. false: it can't
bool thing_write_s(const thing *t, const void *data, size_t length);
bool thing_write_b(const thing *t, const void *data, size_t length, size_2d pos);

// This function is super magic: call it, and what's printed to stdout and stderr goes to
// this thing, and stdin comes from it. NULL (or closing the thing): they're as they were
void __libc_set_default_output(const thing *t);

#endif
