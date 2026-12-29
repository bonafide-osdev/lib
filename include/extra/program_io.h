// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_PROGRAM_IO_H
#define _EXTRA_PROGRAM_IO_H

#include "sys/types.h"
#include "sys/cap.h"

// How a program's started, and what it says to whoever started it (if they want to know).
//
// Its stack pointer is the address of a program_block, or 0. This has the same layout as other
// systems' have: how many arguments there are, their addresses and a NULL, the environment's
// and a NULL, and then pairs of what something is and its value
#define PROGRAM_CONNECTION 0x1000 // its cap for whoever started it (id)
#define PROGRAM_SIGNALS 0x1001 // and the one that signals come from (see extra/signals.h)
#define PROGRAM_ID 0x1002 // getpid's
#define PROGRAM_DIRECTORY 0x1003 // the directory it's in (the address of its path)
#define PROGRAM_FILES 0x1004 // what file descriptors it has (the same: see extra/child_files.h)
#define PROGRAM_REPLACES 0x1005 // (1) it takes another program's place, which is what it's connected to for now: see below

// That's where stdin, stdout and stderr go, and any other files that it was given. It sends one of
// these, and waits for the answer, which is another. (PROGRAM_ENDED doesn't have one.) status is
// which file descriptor, and in the answer it's 0, or -EBADF or another of errno's. Or it's
// -PROGRAM_LATER: reading or writing would have to wait, so ask again. (Then another of its
// threads can do something else meanwhile. A terminal or a socket still makes them all wait)
#define PROGRAM_WRITE 0x09B1 // data. (The answer's length is how much of it)
#define PROGRAM_READ 0x09B2 // up to length. (The answer has it. None: there won't be any more)
#define PROGRAM_ENDED 0x09B3 // status is what it returned from main, or gave exit. length: or the signal that ended it
#define PROGRAM_SEEK 0x09B4 // data is a program_seek, and so is the answer's: at is where it is now
#define PROGRAM_CLOSE 0x09B5 // it won't use that one again

#define PROGRAM_REPLACED 0x09B6 // another process takes its place (exec). The cap with it is that one's process

#define PROGRAM_LATER 0x1000 // (errno's are all less)

#define PROGRAM_IO_MAX 4096 // the most data in one

typedef struct program_io_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 length; // how much data there is (or see PROGRAM_READ)
	int status;
	char data[];
} program_io;

typedef struct program_seek_s {
	s64 at;
	int whence; // (lseek's)
	int pad;
} program_seek;

// exec: a program has loader start another, which has its pid, and gives it all that it has. The new one waits for that
// before main. First there's what it has started, and its files and theirs, one at a time. (If one of those can't be
// taken, the old one goes on as it was.) Then its connection and its signals, and the caps of what it started.
// Whoever started the old one only has to use another cap for its process. The answer to each, apart from
// PROGRAM_BECOME and PROGRAM_PENDING, is a program_file, for its status
#define PROGRAM_FILE 0x09C1
#define PROGRAM_BECOME 0x09C2 // with two caps: PROGRAM_CONNECTION's and PROGRAM_SIGNALS's
#define PROGRAM_PENDING 0x09C3 // the last one. set is the signals that came meanwhile
// (a program with a libc from before these were added ends when it gets one)
#define PROGRAM_CHILD 0x09C4 // one that it started. They're known by their order after this, from 0
#define PROGRAM_PIPE 0x09C5 // a pipe, or more of what's in it. This is before the files that are its ends
#define PROGRAM_SHARE 0x09C6 // a child has the last PROGRAM_FILE too
#define PROGRAM_CHILD_CAP 0x09C7 // with a cap, if it could be moved (or else it's sent again)
#define PROGRAM_CHILD_ASKED 0x09C8 // what a child asked for that hasn't been answered, and the cap that came with it

typedef struct program_file_s {
	u32 type;
	u32 data_length; // (without these two)
	u64 fds; // which file descriptors are for it (a bit for each)
	s64 at; // (or which pipe it's an end of)
	int kind, flags, number; // (all of these are files.c's)
	int status; // (the answer's: 0, or -ENOMEM)
	char given;
	bool gone;
	char path[]; // (ended by a 0)
} program_file;

typedef struct program_become_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 blocked, ignored; // signals
	u32 set;
	u32 alarm; // alarm's seconds
	int terminal_in, terminal_out;
} program_become;

typedef struct program_child_s {
	u32 type;
	u32 data_length; // (without these two)
	int pid;
	int status; // (waitpid's, if it has ended)
	bool ended;
} program_child;

typedef struct program_pipe_s {
	u32 type;
	u32 data_length; // (without these two)
	u64 pipe; // which one
	bool open[2]; // the reader, and the writer
	u16 length;
	char data[];
} program_pipe;

typedef struct program_share_s {
	u32 type;
	u32 data_length; // (without these two)
	u64 fds; // which of the child's file descriptors are for it
	int child;
	int pad;
} program_share;

typedef struct program_child_cap_s {
	u32 type;
	u32 data_length; // (without these two)
	int child;
	enum { CHILD_CONNECTION, CHILD_SIGNALS, CHILD_PROCESS, CHILD_CAPS } which;
	bool killed; // SIGKILL was sent
} program_child_cap;

typedef struct program_child_asked_s {
	u32 type;
	u32 data_length; // (without these two)
	int child;
	int pad;
	program_io io;
} program_child_asked;

// Give the new one one of those, and maybe a cap. Returns its answer's status, or -EIO if it's gone
typedef int (*program_give)(void *message, size_t size, cap_id *cap);

// Is there someone who can be told, and nothing that can't be given to another process ?
bool __program_can_be_replaced(void);
// Have the program that this is connected to take this one's place. If it returns, it couldn't, and nothing has changed
void __program_replace(cap_id to, cap_id process);

// (libc's own. cstart.c and the system calls use these)
void __program_connected(cap_id cap, const char *files);
void __program_take_over(cap_id from);
void __program_ended(int status, int signal);
// (wait: or else these can return -PROGRAM_LATER)
int __program_read(int fd, void *to, size_t max, bool wait);
int __program_write(int fd, const void *from, size_t count, bool wait);
s64 __program_seek(int fd, s64 pos, int whence);
void __program_close(int fd);

#endif
