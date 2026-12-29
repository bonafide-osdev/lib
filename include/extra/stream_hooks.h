// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_STREAM_HOOKS_H
#define _EXTRA_STREAM_HOOKS_H

#include "sys/types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Something that isn't a file, but that read, write and close work on (libudp's sockets are). These return
// what those do, or -EBADF or another of errno's
typedef struct stream_hooks_s {
	int (*read)(void *cookie, void *to, size_t max);
	int (*write)(void *cookie, const void *from, size_t count);
	int (*close)(void *cookie);
	int (*set_flags)(void *cookie, int flags); // (fcntl's F_SETFL)
} stream_hooks;

// Give one a file descriptor. (-1: there are too many)
int __libc_add_stream(const stream_hooks *hooks, void *cookie);
// The cookie of a file descriptor. (NULL: it isn't one of these)
void *__libc_get_stream(int fd, const stream_hooks *hooks);

// (for poll) What can be done with an end of a pipe without waiting. -1: it isn't one, or it was given to this program
// by who started it, who isn't asked
#define PIPE_CAN_READ 1
#define PIPE_CAN_WRITE 2
#define PIPE_OVER 4 // the other end is closed
int __libc_pipe_events(int fd);

#ifdef __cplusplus
};
#endif

#endif
