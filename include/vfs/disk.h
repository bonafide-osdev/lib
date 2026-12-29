//              ---- disk.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_DISK_H
#define _VFS_DISK_H

#include "vfs/messages.h"

#define VFS_DISK_REGISTER 0xF5DA
#define VFS_DISK_FS_DRIVER 0xF5FD
#define VFS_DISK_GONE 0xF5DE

#define VFS_DISK_READ 0xF5D1
#define VFS_DISK_WRITE 0xF5D3
#define VFS_DISK_SYNC 0xF5D5

// (VFS_DISK_REGISTER) a driver tells VFS that it has a disk
typedef struct vfs_disk_register_s {
	vfs_packet header;
	u32 localid; // the driver's id for it
	u32 block_size; // how big each block is
	u64 blocks; // how many blocks the disk is made up of
	u32 readable; // can we read the disk ? (kinda useless if we can't)
	u32 writable; // can we write to the disk ?
} vfs_disk_register;

// (VFS_DISK_GONE) the driver doesn't have it any more: a disc was taken out
typedef struct vfs_disk_gone_s {
	vfs_packet header;
	u32 localid;
} vfs_disk_gone;

// (VFS_DISK_FS_DRIVER) VFS tells a driver that an FS driver has one of its disks now
typedef struct vfs_disk_fs_driver_s {
	vfs_packet header;
	u32 localid; // which disk
	cap_id cap; // to talk to the FS driver with
} vfs_disk_fs_driver;

// The most that can be read, or written, at once, in bytes
#define VFS_DISK_READ_MAX 8192

// (VFS_DISK_READ) read some blocks. VFS and the FS driver that has the disk can ask
typedef struct vfs_disk_read_s {
	vfs_packet header;
	u32 localid; // the driver's id for the disk
	u32 uid; // comes back with the answer, so whoever asked knows what it's for
	u64 block; // the first one
	u32 count; // how many
	u32 pad; // (so it's the same for x86 and AMD64)
} vfs_disk_read;

// (VFS_DISK_READ) and the answer
typedef struct vfs_disk_read_reply_s {
	vfs_packet header;
	u32 localid;
	u32 uid;
	u32 count; // how many blocks there are here (0: it couldn't read them)
	char data[];
} vfs_disk_read_reply;

// (VFS_DISK_WRITE) write some blocks. Only the FS driver that has the disk asks. The answer's a
// vfs_disk_read_reply without data: count is how many were written (0: it didn't work, but
// some of them could have been)
typedef struct vfs_disk_write_s {
	vfs_packet header;
	u32 localid;
	u32 uid;
	u64 block;
	u32 count;
	u32 pad;
	char data[];
} vfs_disk_write;

// (VFS_DISK_SYNC) make sure that what's been written stays there if the power goes. (Until then, or
// about a second later, the disk could have some of it in memory.) The answer's the same as for a
// write: count is 1, or 0 if it (or doing it since the last time) didn't work
typedef struct vfs_disk_sync_s {
	vfs_packet header;
	u32 localid;
	u32 uid;
} vfs_disk_sync;

#endif
