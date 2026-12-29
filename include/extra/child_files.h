// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_CHILD_FILES_H
#define _EXTRA_CHILD_FILES_H

#include "sys/types.h"
#include "sys/cap.h"

// The files that a program gives one that it starts (libauth's posix_spawn does). They're still this
// program's: the child asks us to read and write them (see extra/program_io.h), so they're both at
// the same place in a file, and a pipe or a socket can be one.
// These return what read and so on do, or -EBADF or another of errno's. If a pipe would have to be
// waited for, reading and writing return -PROGRAM_LATER instead

#define FILES_MAX 64 // how many file descriptors a program can have

typedef struct child_files_s child_files;

// All of the ones that are open now. (NULL: there's no memory)
child_files *__child_files_copy(void);
// Change what the child will have, before it starts
int __child_files_open(child_files *c, int fd, const char *path, int flags);
int __child_files_dup2(child_files *c, int from, int to);
int __child_files_close(child_files *c, int fd);
// Close what isn't for it (FD_CLOEXEC), and say what there is: what goes in types is a letter for each,
// from 0, and a 0 at its end
#define FILE_TYPE_NONE '-'
#define FILE_TYPE_TERMINAL 't'
#define FILE_TYPE_FILE 'f'
#define FILE_TYPE_PIPE 'p'
#define FILE_TYPE_SOCKET 's'
void __child_files_ready(child_files *c, char types[FILES_MAX + 1]);

int __child_files_read(child_files *c, int fd, void *to, size_t max);
int __child_files_write(child_files *c, int fd, const void *from, size_t count);
s64 __child_files_seek(child_files *c, int fd, s64 pos, int whence);
// Have these open in place of what this program has, and free c. (NULL: have none)
void __child_files_use(child_files *c);
// (closes what's still open)
void __child_files_free(child_files *c);

// (for libc itself) What this program was given, by who started it
void __files_given(const char *types);
// (and for exec: see extra/program_io.h) Can they all be another process's, with those of what this one started ? A socket
// is only this one's
struct program_file_s;
struct program_pipe_s;
bool __files_can_move(void);
// Give each one (until give returns something other than 0, which this returns too)
int __files_move(int (*give)(void *message, size_t size, cap_id *cap));
// Close those that aren't for it (FD_CLOEXEC). close_given does it for those that whoever started this gave it
void __files_leave(void (*close_given)(int fd));
int __files_taken(const struct program_file_s *f, size_t size);
int __files_pipe_taken(const struct program_pipe_s *p, size_t size);
// The last one is a child's too
void __files_shared(child_files *c, u64 fds);
// (there are no more)
void __files_all_taken(void);
child_files *__child_files_new(void); // (none are open. NULL: there's no memory)

#endif
