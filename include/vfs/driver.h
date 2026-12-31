//              ---- driver.h ----
// this source code (making up part of the VFS interface)
// is copyright 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _VFS_DRIVER_H
#define _VFS_DRIVER_H

#include "vfs/disk.h"
#include "vfs/file.h"
#include "vfs/fs.h"

// What the drivers for file systems that are on disks need (in libfsdriver, which is with libvfs):
// it does the talking to devmgr, VFS and the disk's driver

// A disk that we have
typedef struct fs_disk_s {
	struct fs_disk_s *next;
	u32 id; // VFS's for it
	cap_id driver; // how to talk to the disk's driver (CAP_ALL: it has ended, and could be started again)
	bool lost; // that has been too long
	u32 localid; // its id for the disk
	u64 first; // and its number for the first block (it could be a partition)
	u64 blocks; // how many there are
	u32 block_size;
	bool writable;
	u32 user; // who the request that's being done is for (0: the system)
	u32 flags; // and its VFS_FILE_* flags
	bool changed; // has something been written since the last time that it was tidied ?
	void *fs; // what the file system keeps about it
} fs_disk;

// The most that a driver can look at to find out if a disk has its file system, in bytes
#define FS_CHECK_MAX 1024

// What a file system does. Paths only have the part that's after the mount point
typedef struct fs_driver_s {
	const char *name; // ("EXT2") for messages
	const char *type; // ("ext2") what VFS says that it is
	u32 check_at; // where to look to see if a disk is one, in bytes
	u32 check_size;
	// Is it ? (Only its size is known, and it can't be read yet.) If it has a name, that goes in label
	bool (*is_ours)(const fs_disk *disk, const void *data, char label[16]);
	// It's been given to us. false: it can't be used
	bool (*start)(fs_disk *disk);
	// It's gone, so forget it. (NULL: there's nothing to do)
	void (*stop)(fs_disk *disk);
	// Read some of a file. *count is how much there's room for, and then how much there was
	vfs_file_status (*read)(fs_disk *disk, const char *path, u64 offset, void *to, u32 *count, u64 *size);
	// Some of what's in a directory (skipping first of them), or just the file if it's one. Returns
	// how many, or -1: there isn't one, or -2: whoever's asking can't see it
	int (*list)(fs_disk *disk, const char *path, size_t first, vfs_file_entry *to, size_t max);
	// Do what's asked. *size is how big the file is then. (NULL: we can only read)
	vfs_file_status (*write)(fs_disk *disk, const vfs_file_ask *ask, u64 *size);
	// Nothing's been written for a second, or someone wants it all to be safe: write anything that's
	// been left until later. (NULL: there never is)
	bool (*tidy)(fs_disk *disk);
	bool links; // can it make symbolic links ?
	bool owners; // does it know whose files are, and does its list know VFS_FILE_ITSELF ?
} fs_driver;

// There's a symbolic link in a path (see vfs/file.h). end is how much of the path is for it and what's before
// it, and to is where it goes. It's for VFS to follow, so read and write return what this does, and
// list anything. (Unless it's all of the path: then list has to have its entry as well)
vfs_file_status fs_link(size_t end, const char *to, size_t length);

// Be a driver. It only returns if it couldn't start
int fs_driver_main(const fs_driver *fs);

// Use the disk's blocks. These wait for its driver, and say so if it didn't work.
// If something can't be written, the disk is read-only from then on
bool fs_disk_read(fs_disk *disk, u64 block, u32 count, void *to);
bool fs_disk_write(fs_disk *disk, u64 block, u32 count, const void *from);
bool fs_disk_sync(fs_disk *disk); // is all that's been written safe now ?

#endif
