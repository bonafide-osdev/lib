//              ---- file.h ----
// this source code (making up part of the VFS interface)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _VFS_FILE_H
#define _VFS_FILE_H

#include "vfs/messages.h"

#define VFS_FILE_READ 0xF5F2D
#define VFS_FILE_WRITE 0xF5F3E
#define VFS_FILE_LIST 0xF5F15
#define VFS_FILE_SYNC 0xF5F5C
#define VFS_MOUNTS 0xF5F70
#define VFS_FILE_PATH 0xF5F9A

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
#define VFS_FILE_LINK 0x100 // with CREATE and NEW: make a symbolic link. The data is where it goes (without a 0)
#define VFS_FILE_TIME 0x200 // (by itself) offset is when it was changed (see vfs_file_entry), instead of now. It can be a
                            // directory, or a link itself
#define VFS_FILE_MODE 0x400 // (by itself) offset is who can use it from now on (VFS_MODE_*). Only its owner can say
#define VFS_FILE_OWNER 0x2000 // (by itself) offset is whose it is from now on. Only the system can say
// (VFS_FILE_READ, VFS_FILE_LIST, VFS_FILE_PATH) and what to do if it's a link itself: say what's in it, or
// about it, instead of going where it goes
#define VFS_FILE_NO_FOLLOW 0x80

#define VFS_FILE_OPEN 0x800 // (VFS_FILE_READ, VFS_FILE_WRITE) the program has had it open since it was allowed to. So if it's the
                            // user's own, it still is (they could have changed its mode anyway)
#define VFS_FILE_ITSELF 0x1000 // (VFS_FILE_LIST) if it's a directory, say what it is, and not what's in it. (There's no name)

#define VFS_FILE_SHARES 0x4000 // (VFS_FILE_READ, or VFS_FILE_WRITE by itself) the data is an array of vfs_share: which other users
                               // can use it. Writing changes all of them, and only its owner can

// Who can use a file, as in unix: 0400 is for its owner to read it, 0200 to write to it, and 0100 to run it (or for a
// directory, to use what's in it). 0040 and so on are for its group, and 0004 and so on for everyone else.
// Not all file systems have these. What's part of the system can use everything, and so can anyone if it's the
// system's own (its owner is 0): then only mount points say who can. But what's in a directory like that can only be
// deleted or renamed by its own owner, unless it's the system's too. A user's group has the same number as they do
#define VFS_MODE_ALL 07777
#define VFS_MODE_KNOWN 0x10000 // (there is one. Without this it isn't known, or in a request it's the usual one)
#define VFS_MODE_NOT 20 // (in a request) how far up umask is: what's taken out of the mode, unless its directory says who can
                        // use what's made in it

// (VFS_FILE_SHARES) What another user can do, whatever its mode says about everyone else. As on Linux, the
// mode's part for the group is the most that any of them can, so chmod can take that away from them all
#define VFS_SHARE_READ 4
#define VFS_SHARE_WRITE 2
#define VFS_SHARE_USE 1 // run it, or for a directory, use what's in it
#define VFS_SHARE_NEW 0x100 // (a directory) and what's made in it from now on is shared with them too
#define VFS_SHARES_MAX 32
typedef struct vfs_share_s {
	u32 user;
	u32 may; // VFS_SHARE_*
} vfs_share;

// (VFS_FILE_READ, VFS_FILE_WRITE) read or write some of a file. A program asks VFS, which asks
// the FS driver. (VFS_FILE_LIST) or the same for what's in a directory: offset is which to start
// with (from 0), and count is still in bytes. (VFS_MOUNTS) or what VFS has file systems on.
// (VFS_FILE_SYNC) or for the whole file system that's in the path to be safe if the power goes.
// (VFS_FILE_PATH) or for where something really is: VFS answers with its path, without any links, "."
// or "..", and with a 0 at its end. It's /mount/dir/file, and the status says which sort of thing it is.
// A path always says which mount point it's on. These are the same (and the FS driver only gets the
// last part):
//  :home:/dir/file
//  /home/dir/file   as programs from Linux would have it
// Each user has their own mount points, which auth knows (see auth_get_mount): one is a directory
// that's on some file system. They can have all of the file systems too, by their own names: that's
// the disk's label, or its number (VFS's id) if it doesn't have one or another has it already. Or
// it's what the file system is called if it doesn't use a disk ("mem"). "/" isn't on any: it's a directory
// of them, and it's what's above each one. (So with "..", a path can only get to the user's others.)
//
// A symbolic link has any path in it: those that don't start with "/" or ":" are from the directory that
// the link's in. Only VFS follows them, as they can go to another file system. A driver that gets to one
// says vfs_file_link, and its answer's data is where it goes. size is how much of the path was for
// the link and what's before it. If that's all of it, it's only for reading the link or writing to it: to
// delete it, rename it, or make something new it's just a name, and VFS_FILE_LIST has its entry.
// ".." is what's above the place that a link goes to, as in unix. Drivers never get those, or "."
typedef struct vfs_file_ask_s {
	vfs_packet header;
	u64 offset; // where to start
	u32 uid; // comes back with the answer
	u32 count; // how many bytes
	u32 disk; // (for the FS driver: VFS's id for it)
	u32 flags;
	u32 user; // whose mount points, if the program isn't a user's itself (0: all file systems). (For the FS
	          // driver: who's asking, which VFS has made sure of. 0: the system)
	u32 mode; // (VFS_FILE_CREATE) VFS_MODE_KNOWN, and who can use it if it's made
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
	vfs_file_link, // it's a link (see above). Programs only get this if they said VFS_FILE_NO_FOLLOW
	vfs_file_many_links, // they go to each other, or there are more than anyone needs
	vfs_file_no_links, // (VFS_FILE_LINK) the file system can't have them
	vfs_file_long_path, // it is once its links have been followed
	vfs_file_not_allowed, // whoever's asking can't do that with it
	vfs_file_no_owners, // (VFS_FILE_SHARES) the file system doesn't have those
} vfs_file_status;

#define VFS_ENTRY_FILE 0
#define VFS_ENTRY_DIRECTORY 1
#define VFS_ENTRY_LINK 2

// (VFS_FILE_LIST) the answer's data is an array of these. (For a file, it's just that one)
typedef struct vfs_file_entry_s {
	u64 size;
	u32 directory; // is it one ? (VFS_ENTRY_*)
	u32 time; // when it was last changed, in seconds from the start of 1970 (0: nobody knows)
	u32 owner; // which user (0: the system)
	u32 mode; // VFS_MODE_KNOWN, and who can use it (0: the file system doesn't have those)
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
	u32 user; // (from VFS) whose program it is (0: the system's)
	char data[]; // (not for VFS_FILE_WRITE, unless a driver says that there's a link)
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
// Find out where something really is (see VFS_FILE_PATH). follow: if it's a link itself, where that goes.
// size can be NULL. Returns VFS_ENTRY_*, or -ENOENT or another of errno's
// Which other users can use a file ? Returns how many there are (it could be more than max), or -1 (see errno)
int vfs_get_shares(const char *path, vfs_share *to, size_t max);
// Change that, to only these. false: see errno
bool vfs_set_shares(const char *path, const vfs_share *shares, size_t count);
// Whose program is this ? (0: the system's, or there's no VFS)
u32 vfs_who(void);
int vfs_real_path(const char *path, bool follow, char to[VFS_PATH_MAX], u64 *size);
// Wait until everything that's been written is safe, even if the power goes. false: it might not be.
// (It happens by itself about a second after it's written, or 5 if the disk is busy. sync and fsync do this too)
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
