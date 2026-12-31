// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* The system calls that are for files (see libc-syscalls.h) */

#ifndef files_h
#define files_h

#include <sys/types.h>
#include <sys/stat.h>
#include "sys/types.h"
#include "extra/file_hooks.h"

int file_open(int *error, const char *name, int flags, int mode);
int file_close(int *error, int fd);
ssize_t file_read(int *error, int fd, void *buf, size_t count);
ssize_t file_write(int *error, int fd, const void *buf, size_t count);
int file_unlink(int *error, const char *name);
int file_fcntl(int *error, int fd, int what, int arg);
off_t file_lseek(int *error, int fd, off_t pos, int whence);
int file_stat(int *error, const char *path, struct stat *pstat);
int file_fstat(int *error, int fd, struct stat *pstat);
int file_isatty(int *error, int fd);
bool file_path(int fd, char path[FILE_PATH_MAX]); /* where it is. false: it isn't a file */

/* What stdin, stdout and stderr are, unless whoever started the program gave it something else.
 * (freestanding.c has these) */
ssize_t terminal_read(void *buf, size_t count);
ssize_t terminal_write(int fd, const void *buf, size_t count);

/* An end of a pipe. Reading waits until there's something, or no writer (0), and writing until there's
 * room for it, or no reader (-EPIPE). Without wait they return -PROGRAM_LATER */
struct pipe;
struct pipe *pipe_new(void); /* (with both ends) */
void pipe_close(struct pipe *p, bool writer);
int pipe_read(struct pipe *p, void *to, size_t max, bool wait);
int pipe_write(struct pipe *p, const void *from, size_t count, bool wait);
int pipe_events(struct pipe *p, bool writer); /* (see __libc_pipe_events) */
/* Copy some of what's in it, from this far in. Returns how much */
size_t pipe_look(struct pipe *p, size_t from, void *to, size_t max);
/* (for exec) One that another process had, which knew it as id. (NULL: there's no memory, or for pipe_find, no such one) */
struct pipe *pipe_taken(u64 id, bool reader, bool writer);
struct pipe *pipe_find(u64 id);

#endif
