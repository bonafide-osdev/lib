// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_SIGNALS_H
#define _EXTRA_SIGNALS_H

#include "sys/types.h"
#include "sys/cap.h"

// Signals are messages. A program that another one started has a cap that only they come from (see
// extra/program_io.h), and libc has a thread which waits for them and calls what signal and sigaction
// set. So a handler isn't run by the thread that it's for in other systems: it can wait for a lock,
// and it can't longjmp to what main was doing. When whoever started it is gone, that's SIGHUP
#define PROGRAM_SIGNAL 0x519A1

typedef struct program_signal_s {
	u32 type;
	u32 data_length; // (without these two)
	int signal;
} program_signal;

// (these are for what starts programs: see extra/children.h)
// Do what this program does for a signal
void __signal_arrived(int signal);
// Something was received, which could be a signal that another thread was meant to get. (True: it was)
bool __signal_message(cap_id from, const void *message, size_t size);
// What kill uses for anything but this program. pid can be 0: all that it started. It returns 0,
// or -ESRCH or another of errno's
void __libc_set_kill(int (*kill)(int pid, int signal));

// (libc's own)
void __signals_from(cap_id cap);
void __set_pid(int pid);
int signal_kill(int *error, int pid, int signal);
// (for exec: see extra/program_io.h) Do nothing about any more of them, and say what's blocked and ignored
void __signals_hold(u32 *blocked, u32 *ignored);
// Stop waiting for them: returns the cap, for another process
cap_id __signals_leave(void);
// All that have come (once it has that cap)
u32 __signals_left(void);
void __signals_take(u32 blocked, u32 ignored);

#endif
