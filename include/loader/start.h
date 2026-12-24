#ifndef _LOADER_START_H
#define _LOADER_START_H

#include "sys/types.h"
#include "sys/cap.h"

// Starting programs after boot. loader does it: auth has caps for it, as it has for
// services ("loader")

#define LOADER_START 0x10AD

// (LOADER_START) start a program. loader sends it back, with the answer
typedef struct loader_start_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 user; // whose it'll be. Only for a program that nobody's logged in to: otherwise it's that user's
	bool ok;
	u32 host; // which machine to start it on (a cluster_machine's host. 0: this one)
	bool connect; // send two caps with the answer: one to talk to it (see extra/program_io.h), and its process
	char name[256]; // ("crash", or a path for VFS: "/dir/program.bin". It's ended by a 0)
	u32 count; // how many arguments it has (0: only its name)
	u32 length; // of all of them
	char arguments[]; // (each is ended by a 0. The answer doesn't have them)
} loader_start;

#define LOADER_ARGUMENTS_MAX 8192

// (libauth) Start a program: user's (from auth), or 0 for the same user as this one. true: it
// has started, though it could still go wrong
bool program_start(const char *name, u32 user);
// The same, but it doesn't wait for the answer, which comes from program_loader()
bool program_ask(const char *name, u32 user);
cap_id program_loader(void);

// One that's running
typedef struct program_s {
	cap_id connection; // what it reads and prints comes from this
	cap_id process; // (process_destroy ends it)
} program;

// Start one with arguments. (The first is what it's called, as main gets it.) If p isn't NULL, it's
// for program_wait
bool program_run(const char *name, size_t count, char *const arguments[], u32 user, program *p);
// The same, on another machine (see net/cluster.h). It still has this one's files, network and consoles
bool program_run_on(u32 host, const char *name, size_t count, char *const arguments[], u32 user, program *p);
// Print what a program prints, and give it what's typed here, until it ends. Ctrl-C ends it, if
// what's typed here comes from a console. Returns what it did (or gave exit), or one of these. p's caps
// are destroyed
int program_wait(program *p);
#define PROGRAM_CRASHED -1000 // it ended without saying
#define PROGRAM_STOPPED -1001 // it was Ctrl-C

#endif
