// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_FILE_HOOKS_H
#define _EXTRA_FILE_HOOKS_H

#include "sys/types.h"

// How to write (these are the same as VFS's)
#define FILE_CREATE 0x01 // make it if it isn't there
#define FILE_NEW 0x02 // it can't be there already
#define FILE_TRUNCATE 0x04 // take out all that's in it first
#define FILE_APPEND 0x08 // at its end, whatever offset is
#define FILE_DELETE 0x10 // no: delete it
#define FILE_DIRECTORY 0x20 // it's a directory: only to make or delete it
#define FILE_RENAME 0x40 // from is its new path, with a 0 at its end
#define FILE_TIME 0x200 // offset is when it was changed, in seconds from the start of 1970
#define FILE_LINK 0x100 // it's a symbolic link: from is where it goes. (With CREATE and NEW)

// What sort of thing is it ? (These are VFS's too)
#define FILE_IS_FILE 0
#define FILE_IS_DIRECTORY 1
#define FILE_IS_LINK 2

// Where libc's files (fopen, open, stat, ...) come from. NULL: there aren't any. (libvfs sets
// these: see vfs_files_for_libc)
typedef struct file_hooks_s {
	// Read some of a file. Returns how many bytes (0 at its end), or -ENOENT or another of
	// errno's (-EISDIR: it's a directory). size gets the size of the whole file (it can be NULL)
	int (*read)(const char *path, u64 offset, void *to, size_t max, u64 *size);
	// Write some, and return the same. It can do less than all of it
	int (*write)(const char *path, u64 offset, const void *from, size_t count, u32 flags, u64 *size);
	// When was a file (or a link itself) last changed ? (In seconds from the start of 1970. 0: nobody knows)
	u32 (*changed)(const char *path);
	// Get where something really is, without any links or "..". follow: if it's a link itself, where that
	// goes. Returns FILE_IS_*, or -ENOENT and so on. size is as read's (or how long what's in a link is)
	int (*real)(const char *path, bool follow, char to[], u64 *size);
	// Get what's in a link (without a 0). Returns how long that is, or -EINVAL if it isn't one
	int (*read_link)(const char *path, char *to, size_t max);
} file_hooks;

void __libc_set_files(const file_hooks *hooks);

// The whole path of what a program calls a file, which can be from the directory that it's in (chdir's).
// Returns 0, or -ENAMETOOLONG or -ENOENT. The path is like /home/dir/file, without any . in it. There can be a ..
// after something that could be a link: only what has the files knows
#define FILE_PATH_MAX 256 // (with the 0 that ends it: VFS's VFS_PATH_MAX)
int __libc_full_path(const char *name, char path[FILE_PATH_MAX]);
// (the same, from another directory)
int __libc_full_path_from(const char *directory, const char *name, char path[FILE_PATH_MAX]);
bool __libc_has_files(void);
// The hooks, which say -ENOENT if there aren't any files
int __libc_real_path(const char *path, bool follow, char to[FILE_PATH_MAX], u64 *size);
int __libc_read_link(const char *path, char *to, size_t max);
int __libc_make_link(const char *path, const char *to);
int __libc_set_time(const char *path, bool follow, time_t when); // (its errors are errno's, with a -)

// What _exit calls first. (vfork's child isn't a process, so it only looks as if it ends)
void __libc_set_exit(void (*first)(int status));

#endif
