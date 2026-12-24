//              ---- file.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_FILE_H
#define _VFS_FILE_H

#include "vfs/messages.h"

#define VFS_FILE_READ 0xF5F2D
#define VFS_FILE_WRITE 0xF5F3E

// The most that can be read or written at once, in bytes. (Only 16 KiB of messages can wait
// for someone)
#define VFS_FILE_READ_MAX 8192
#define VFS_PATH_MAX 256 // (with the 0 that ends it)

// (VFS_FILE_WRITE) how to
#define VFS_FILE_CREATE 0x01 // make it if it isn't there
#define VFS_FILE_NEW 0x02 // it can't be there already
#define VFS_FILE_TRUNCATE 0x04 // take out all that's in it first
#define VFS_FILE_APPEND 0x08 // at its end, whatever offset is
#define VFS_FILE_DELETE 0x10 // no: delete it (there can't be data)

// (VFS_FILE_READ, VFS_FILE_WRITE) read or write some of a file. A program asks VFS, which asks
// the FS driver. The path's one of these (and the FS driver only gets the last part):
//  /dir/file       on whichever disk has it. A new one's on the first that can be written to
//  :2:/dir/file    on VFS's disk 2
//  :mem:/dir/file  on the file system with that name, if it doesn't use a disk
typedef struct vfs_file_ask_s {
	vfs_packet header;
	u64 offset; // where to start
	u32 uid; // comes back with the answer
	u32 count; // how many bytes
	u32 disk; // (for the FS driver: VFS's id for it)
	u32 flags; // (VFS_FILE_WRITE)
	char path[VFS_PATH_MAX];
	char data[]; // (VFS_FILE_WRITE)
} vfs_file_ask;

typedef enum {
	vfs_file_ok = 1,
	vfs_file_not_found,
	vfs_file_error, // it couldn't be read, or written
	vfs_file_read_only,
	vfs_file_exists, // (VFS_FILE_NEW)
	vfs_file_full, // there's no room for it
} vfs_file_status;

// (VFS_FILE_READ, VFS_FILE_WRITE) and the answer
typedef struct vfs_file_answer_s {
	vfs_packet header;
	u64 size; // how big the whole file is
	u32 uid;
	u32 status; // vfs_file_status
	u32 count; // how many bytes there are here (less than what was asked for: that's the end),
	           // or were written
	u32 pad;
	char data[]; // (VFS_FILE_READ)
} vfs_file_answer;

// These are in libvfs, for programs that auth knows (see auth/auth.h).
// (Another thread that's waiting for any message could get the answers to these)

// Read some of a file. Returns how many bytes (0 at its end), or -1. size gets the size of
// the whole file (it can be NULL)
int vfs_read(const char *path, u64 offset, void *to, size_t max, u64 *size);
// Write some, with VFS_FILE_* flags. Returns how many bytes (it can be less than all of them),
// or -1
int vfs_write(const char *path, u64 offset, const void *from, size_t count, u32 flags, u64 *size);
bool vfs_delete(const char *path);
// Get memory (balloc's: bunalloc it) with a whole file in it. NULL: it couldn't be read, it's
// empty, or it's bigger than max
void *vfs_load(const char *path, size_t *size, size_t max);

// Call this, and libc's files (fopen, open, stat, ...) are VFS's
void vfs_files_for_libc(void);

#endif
