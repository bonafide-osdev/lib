//              ---- file.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_FILE_H
#define _VFS_FILE_H

#include "vfs/messages.h"

#define VFS_FILE_READ 0xF5F2D

// The most that can be read at once, in bytes. (Only 16 KiB of messages can wait for someone)
#define VFS_FILE_READ_MAX 8192
#define VFS_PATH_MAX 256 // (with the 0 that ends it)

// (VFS_FILE_READ) read some of a file. A program asks VFS, which asks the FS driver.
// The path's "/dir/file" for whichever disk has it, or ":2:/dir/file" for VFS's disk 2.
// (The FS driver only gets the part after that)
typedef struct vfs_file_read_s {
	vfs_packet header;
	u64 offset; // where to start
	u32 uid; // comes back with the answer
	u32 count; // how many bytes
	u32 disk; // (for the FS driver: VFS's id for it)
	u32 pad; // (so it's the same for x86 and AMD64)
	char path[VFS_PATH_MAX];
} vfs_file_read;

typedef enum {
	vfs_file_ok = 1,
	vfs_file_not_found,
	vfs_file_error, // it couldn't be read
} vfs_file_status;

// (VFS_FILE_READ) and the answer
typedef struct vfs_file_read_reply_s {
	vfs_packet header;
	u64 size; // how big the whole file is
	u32 uid;
	u32 status; // vfs_file_status
	u32 count; // how many bytes there are here (less than what was asked for: that's the end)
	u32 pad;
	char data[];
} vfs_file_read_reply;

// These are in libvfs, for programs that auth knows (see auth/auth.h).
// (Another thread that's waiting for any message could get the answers to these)

// Read some of a file. Returns how many bytes (0 at its end), or -1. size gets the size of
// the whole file (it can be NULL)
int vfs_read(const char *path, u64 offset, void *to, size_t max, u64 *size);
// Get memory (balloc's: bunalloc it) with a whole file in it. NULL: it couldn't be read, it's
// empty, or it's bigger than max
void *vfs_load(const char *path, size_t *size, size_t max);

// Call this, and libc's files (fopen, open, stat, ...) are VFS's. They can only be read so far
void vfs_files_for_libc(void);

#endif
