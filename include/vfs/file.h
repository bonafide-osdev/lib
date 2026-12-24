//              ---- file.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_FILE_H
#define _VFS_FILE_H

#include "vfs/messages.h"

#define VFS_FILE_READ 0xF5F2D
#define VFS_FILE_WRITE 0xF5F3E
#define VFS_FILE_LIST 0xF5F15
#define VFS_FILE_SYNC 0xF5F5C
#define VFS_MOUNTS 0xF5F70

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
#define VFS_FILE_DIRECTORY 0x20 // with CREATE and NEW: make a directory. With DELETE: delete one that's empty
#define VFS_FILE_RENAME 0x40 // (by itself) the data is its new path, with the 0 that ends it. If there's a file there, this
                             // takes its place. It can be a directory, but then nothing can be there

// (VFS_FILE_READ, VFS_FILE_WRITE) read or write some of a file. A program asks VFS, which asks
// the FS driver. (VFS_FILE_LIST) or the same for what's in a directory: offset is which to start
// with (from 0), and count is still in bytes. (VFS_MOUNTS) or what VFS has file systems on.
// (VFS_FILE_SYNC) or for the whole file system that's in the path to be safe if the power goes.
// A path always says which mount point it's on. These are the same (and the FS driver only gets the
// last part):
//  :home:/dir/file
//  /home/dir/file   as programs from Linux would have it
// Each user has their own mount points, which auth knows (see auth_get_mount): one is a directory
// that's on some file system. They can have all of the file systems too, by their own names: that's
// the disk's label, or its number (VFS's id) if it doesn't have one or another has it already. Or
// it's what the file system is called if it doesn't use a disk ("mem"). A path can't get out of its
// mount point with "..".
// "/" isn't on any: it's a directory of them
typedef struct vfs_file_ask_s {
	vfs_packet header;
	u64 offset; // where to start
	u32 uid; // comes back with the answer
	u32 count; // how many bytes
	u32 disk; // (for the FS driver: VFS's id for it)
	u32 flags; // (VFS_FILE_WRITE)
	u32 user; // whose mount points, if the program isn't a user's itself (0: all file systems)
	u32 pad;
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
	vfs_file_bad_name, // the file system can't have one that's called that
	vfs_file_is_directory, // it has to be a file
	vfs_file_not_directory, // it has to be a directory
	vfs_file_not_empty, // the directory has something in it
	vfs_file_other_disk, // (VFS_FILE_RENAME) its new path is on another file system
} vfs_file_status;

// (VFS_FILE_LIST) the answer's data is an array of these. (For a file, it's just that one)
typedef struct vfs_file_entry_s {
	u64 size;
	u32 directory; // is it one ? (or a file)
	u32 time; // when it was last changed, in seconds from the start of 1970 (0: nobody knows)
	char name[VFS_PATH_MAX];
} vfs_file_entry;

// (VFS_MOUNTS) and of these
typedef struct vfs_mount_s {
	u64 size; // of the disk, or partition, in bytes (0: it isn't on one)
	u32 disk; // VFS's id for it
	u32 whole; // the disk that it's a partition of (0: it isn't one)
	u32 writable; // can files on it be written ?
	u32 pad;
	char name[16]; // the mount point's: ":home:/file" is on "home"
	char type[16]; // what sort of file system it is
} vfs_mount;

// (all of them) and the answer
typedef struct vfs_file_answer_s {
	vfs_packet header;
	u64 size; // how big the whole file is
	u32 uid;
	u32 status; // vfs_file_status
	u32 count; // how many bytes there are here (less than what was asked for: that's the end),
	           // or were written
	u32 pad;
	char data[]; // (not for VFS_FILE_WRITE)
} vfs_file_answer;

// These are in libvfs, for programs that auth knows (see auth/auth.h).
// (Another thread that's waiting for any message could get the answers to these.) Their paths can be from
// the directory that the program's in too (chdir's)

// Read some of a file. Returns how many bytes (0 at its end), or -1. size gets the size of
// the whole file (it can be NULL)
int vfs_read(const char *path, u64 offset, void *to, size_t max, u64 *size);
// Write some, with VFS_FILE_* flags. Returns how many bytes (it can be less than all of them),
// or -1
int vfs_write(const char *path, u64 offset, const void *from, size_t count, u32 flags, u64 *size);
bool vfs_delete(const char *path);
bool vfs_rename(const char *path, const char *new_path);
// Get some of what's in a directory, starting with this one (from 0). Returns how many (0: there
// are no more), or -1. (For "/", it's the mount points)
int vfs_list(const char *path, u32 first, vfs_file_entry *entries, size_t max);
// The same, for the file systems that there are
int vfs_mounts(u32 first, vfs_mount *mounts, size_t max);
// Wait until everything that's been written is safe, even if the power goes. false: it might not be.
// (It happens by itself about a second after it's written. sync and fsync do this too)
bool vfs_sync(void);
// Use this user's mount points from now on (0: all of the file systems). It's for programs that
// aren't any user's, but do things for them: it changes nothing for the others
void vfs_for_user(u32 user);
// Get memory (balloc's: bunalloc it) with a whole file in it. NULL: it couldn't be read, it's
// empty, or it's bigger than max
void *vfs_load(const char *path, size_t *size, size_t max);

// Call this, and libc's files (fopen, open, stat, ...) are VFS's
void vfs_files_for_libc(void);

#endif
