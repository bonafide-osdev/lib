//              ---- fs.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_FS_H
#define _VFS_FS_H

#include "vfs/messages.h"

#define VFS_FS_REGISTER 0xF5FA
#define VFS_FS_IS_DISK 0xF5F1D

// (VFS_FS_REGISTER) an FS driver tells VFS what it can do
typedef struct vfs_fs_register_s {
	vfs_packet header;
	u32 read; // we support read operations
	u32 write; // we support write operations
	u32 disk; // we store data on a disk
	char name[16]; // (if we don't) what paths call us: ":mem:/file" is for "mem". Ended by a 0
	char type[16]; // what sort we are ("FAT"). Ended by a 0
} vfs_fs_register;

typedef enum {
	vfs_fs_is_disk_inform = 1, // VFS: there's this disk. Is it yours ?
	vfs_fs_is_disk_req, // the FS driver: what's in these blocks ? (at most 2)
	vfs_fs_is_disk_data, // VFS: this is (count is 0: it couldn't read them)
	vfs_fs_is_disk_accept, // the FS driver: it's mine. And VFS, with a cap to talk to the
	                       // disk's driver with: it is now
	vfs_fs_is_disk_reject, // the FS driver: it's not mine
	vfs_fs_is_disk_gone, // VFS: it was yours, but it's gone
	vfs_fs_is_disk_again, // VFS: it's yours, but its driver ended and has been started again. This has a new cap for it
} vfs_fs_is_disk_state;

// (VFS_FS_IS_DISK) working out which FS driver a disk is for
typedef struct vfs_fs_is_disk_s {
	vfs_packet header;
	u32 state; // vfs_fs_is_disk_state
	u32 id; // VFS's id for the disk
	u64 blocks; // how many blocks the disk is made up of
	u64 start; // (req, data) the first block. (VFS's accept) what the disk's driver calls the first
	           // one: it's not 0 for a partition, so add it to every block that the driver's asked for
	u32 count; // (req, data) how many
	u32 block_size;
	u32 localid; // (VFS's accept) the disk's driver's id for it
	u32 readable; // can we read the disk ?
	u32 writable; // can we write to the disk ?
	u32 pad; // (so it's the same for x86 and AMD64)
	char label[16]; // (the FS driver's accept) what the disk's called, if it is. Ended by a 0
	char data[]; // (data)
} vfs_fs_is_disk;

#endif
