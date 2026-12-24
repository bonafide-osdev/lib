#ifndef _LOADER_START_H
#define _LOADER_START_H

#include "sys/types.h"

// Starting programs after boot. loader does it: auth has caps for it, as it has for
// services ("loader")

#define LOADER_START 0x10AD

// (LOADER_START) start a program. loader sends it back, with the answer
typedef struct loader_start_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 user; // whose it'll be. Only for a program that nobody's logged in to: otherwise it's that user's
	bool ok;
	char name[256]; // ("crash", or a path for VFS: "/dir/program.bin". It's ended by a 0)
} loader_start;

// (libauth) Start a program: user's (from auth), or 0 for the same user as this one. true: it
// has started, though it could still go wrong
bool program_start(const char *name, u32 user);
// The same, but it doesn't wait for the answer, which comes from program_loader()
bool program_ask(const char *name, u32 user);
cap_id program_loader(void);

#endif
