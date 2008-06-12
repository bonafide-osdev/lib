//              ---- disk.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_DISK_H
#define _VFS_DISK_H

#include "vfs/messages.h"

#define VFS_DISK_REGISTER 0xF5DA

// (VFS_DISK_REGISTER) a driver tells VFS that it has a disk
typedef struct vfs_disk_register_s {
	vfs_packet header;
	u32 localid; // the driver's id for it
	u32 block_size; // how big each block is
	u64 blocks; // how many blocks the disk is made up of
	u32 readable; // can we read the disk ? (kinda useless if we can't)
	u32 writable; // can we write to the disk ?
} vfs_disk_register;

#endif
