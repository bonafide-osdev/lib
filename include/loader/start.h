// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _LOADER_START_H
#define _LOADER_START_H

#include "sys/types.h"
#include "sys/cap.h"

// Starting programs after boot. loader does it: auth has caps for it, as it has for
// services ("loader")

#define LOADER_START 0x10AD

#define PROGRAM_PATH_MAX 256 // the longest path of one (with the 0)

// (LOADER_START) start a program. loader sends it back, with the answer
typedef struct loader_start_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 user; // whose it'll be. Only for a program that nobody's logged in to: otherwise it's that user's
	bool ok;
	u32 host; // which machine to start it on (a cluster_machine's host. 0: this one)
	bool connect; // send three caps with the answer: one to talk to it (see extra/program_io.h), one to send it
	              // signals with (see extra/signals.h), and its process
	bool process; // or only send the last of those
	char name[PROGRAM_PATH_MAX]; // ("crash", or a path for VFS: "/dir/program.bin". It's ended by a 0)
	bool replaces; // (with connect) it takes the place of the one that asks, whose pid this has: see PROGRAM_REPLACES
	u32 pid; // (the answer has it)
	u32 count; // how many arguments it has (0: only its name)
	u32 variables; // and how many in its environment
	u32 length; // of the text here
	char text[]; // (each is ended by a 0. The answer doesn't have them) The arguments, the environment, which
	             // directory it's in, and what files it has (see PROGRAM_FILES. "": stdin, stdout and stderr)
} loader_start;

#define LOADER_TEXT_MAX 14000 // in one message (16 KB of messages can wait for someone)
#define LOADER_TEXT_ALL (256 * 1024) // for one program

// (LOADER_MORE) text that doesn't fit in the next LOADER_START's message: it goes before that one's. loader
// sends each of these back, without the text, before there can be another
#define LOADER_MORE 0x10AE
typedef struct loader_more_s {
	u32 type;
	u32 data_length; // (without these two)
	bool ok; // (loader's answer. If it isn't, loader has forgotten what came before too)
	char text[];
} loader_more;

// (LOADER_RESTART) end one of the system's services that can be started again, and start it. (Those that can are, whenever they end.)
// loader sends it back, with the answer. Only for users with AUTH_RIGHT_DRIVERS
#define LOADER_RESTART 0x10AF
typedef struct loader_restart_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 answer;
	char name[24]; // ("graphics-engine". It's ended by a 0)
} loader_restart;
enum { loader_restart_none, loader_restart_ok, loader_restart_not_allowed };

// (libauth) Start a program: user's (from auth), or 0 for the same user as this one. true: it
// has started, though it could still go wrong
bool program_start(const char *name, u32 user);
// Restart a service, if it's one that can be (loader_restart_*)
u32 program_restart(const char *name);
// The same, but it doesn't wait for the answer, which comes from program_loader()
bool program_ask(const char *name, u32 user);
cap_id program_loader(void);

// One that's running
typedef struct program_s {
	cap_id connection; // what it reads and prints comes from this
	cap_id signals; // (libauth sends these: see extra/signals.h)
	cap_id process; // (process_destroy ends it)
	u32 pid;
} program;

// Start one with arguments. (The first is what it's called, as main gets it.) If p isn't NULL, it's
// for program_wait. It has the same environment as this one, and is in the same directory
bool program_run(const char *name, size_t count, char *const arguments[], u32 user, program *p);
// The same, on another machine (see net/cluster.h). It still has this one's files, network and consoles
bool program_run_on(u32 host, const char *name, size_t count, char *const arguments[], u32 user, program *p);
// Print what a program prints, and give it what's typed here, until it ends. Ctrl-C is SIGINT, if
// what's typed here comes from a console, and a second one ends it whatever it does. Returns what it did (or gave exit), or one of these. p's caps
// are destroyed
int program_wait(program *p);

// What all of those use. The environment ends with a NULL, and files can be ""
typedef struct program_details_s {
	const char *name;
	u32 host, user;
	size_t count;
	char *const *arguments;
	char *const *environment;
	const char *files;
	const char *directory; // (NULL: the one that this program's in)
	bool apart; // it has a console of its own, and p only gets its process and its pid
	bool replaces; // it's to take this one's place (exec does that)
} program_details;
bool program_run_with(const program_details *d, program *p);
// Where's the file of a program that's only a name ? It's looked for where PATH says (or in the usual places, if there isn't one),
// with or without a .bin at the end
bool program_find(const char *name, char path[PROGRAM_PATH_MAX]);
#define PROGRAM_CRASHED -1000 // it ended without saying
#define PROGRAM_STOPPED -1001 // it was Ctrl-C
#define PROGRAM_SIGNALLED(SIGNAL) (-1100 - (SIGNAL)) // it was another signal

#endif
