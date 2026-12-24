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

// Where libc's files (fopen, open, stat, ...) come from. NULL: there aren't any. (libvfs sets
// these: see vfs_files_for_libc)
typedef struct file_hooks_s {
	// Read some of a file. Returns how many bytes (0 at its end), or -ENOENT or another of
	// errno's (-EISDIR: it's a directory). size gets the size of the whole file (it can be NULL)
	int (*read)(const char *path, u64 offset, void *to, size_t max, u64 *size);
	// Write some, and return the same. It can do less than all of it
	int (*write)(const char *path, u64 offset, const void *from, size_t count, u32 flags, u64 *size);
} file_hooks;

void __libc_set_files(const file_hooks *hooks);

#endif
