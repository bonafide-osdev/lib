// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_CHILDREN_H
#define _EXTRA_CHILDREN_H

#include "sys/types.h"
#include "extra/child_files.h"
#include "extra/program_io.h"
#include "loader/start.h"

// What this program has started. A thread for each does what it asks (reading and writing the files that this program
// gave it) until it ends, and then waitpid finds it. (libauth's posix_spawn uses the first two of these)

// Have start start one, with what it's given, and look after it. files are ours from then on, unless this returns one
// of errno's instead of 0. (No signal is sent to them all meanwhile, so that it can't miss one)
int __child_start(child_files *files, int (*start)(const void *with, program *p), const void *with, int *pid);
// One that waitpid finds, but that never was a process: returns its pid. (-1: there's no memory)
int __child_pretend(int status);
// false: it's gone
bool __program_signal(const program *p, int signal);
// Destroy its caps
void __program_forget(program *p);

// (for exec: see extra/program_io.h) Stop doing what they ask. false: one's taking too long, so nothing has changed
bool __children_hold(void);
void __children_release(void);
// The files of each, from 0, while they're held. (NULL: it has ended). false: there are no more
bool __children_files(int child, child_files **files);
// Say what there is, and then (once there's no way back) give their caps away
int __children_move(program_give give);
void __children_leave(program_give give);
// and in the new program. (These return 0, or one of errno's as -ENOMEM)
int __child_taken(const program_child *c);
int __child_cap_taken(const program_child_cap *c, cap_id cap);
int __child_asked(const program_child_asked *a, size_t size, cap_id with);
void __children_taken(void); // that's all of them

#endif
