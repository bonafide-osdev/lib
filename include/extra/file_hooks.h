#ifndef _EXTRA_FILE_HOOKS_H
#define _EXTRA_FILE_HOOKS_H

#include "sys/types.h"

// Where libc's files (fopen, open, stat, ...) come from. NULL: there aren't any. (libvfs sets
// these: see vfs_files_for_libc)
typedef struct file_hooks_s {
	// Read some of a file. Returns how many bytes (0 at its end), or -1. size gets the size
	// of the whole file (it can be NULL)
	int (*read)(const char *path, u64 offset, void *to, size_t max, u64 *size);
} file_hooks;

void __libc_set_files(const file_hooks *hooks);

#endif
