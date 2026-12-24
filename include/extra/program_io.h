#ifndef _EXTRA_PROGRAM_IO_H
#define _EXTRA_PROGRAM_IO_H

#include "sys/types.h"
#include "sys/cap.h"

// How a program's started, and what it says to whoever started it (if they want to know).
//
// Its stack pointer is the address of a program_block, or 0. This has the same layout as other
// systems' have: how many arguments there are, their addresses and a NULL, the environment's (there
// isn't any yet) and a NULL, and then pairs of what something is and its value
#define PROGRAM_CONNECTION 0x1000 // its cap for whoever started it (id)

// That's where stdin, stdout and stderr go. It sends one of these, and waits for the answer, which
// is another. (PROGRAM_ENDED doesn't have one)
#define PROGRAM_WRITE 0x09B1 // data, which is for stdout or stderr
#define PROGRAM_READ 0x09B2 // up to length of stdin. (The answer has it. None: there won't be any more)
#define PROGRAM_ENDED 0x09B3 // status is what it returned from main, or gave exit

#define PROGRAM_IO_MAX 4096 // the most data in one

typedef struct program_io_s {
	u32 type;
	u32 data_length; // (without these two)
	u32 length; // how much data there is (or see PROGRAM_READ)
	int status;
	char data[];
} program_io;

// (libc's own. cstart.c and the system calls use these)
void __program_connected(cap_id cap);
void __program_ended(int status);

#endif
