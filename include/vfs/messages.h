//              ---- messages.h ----
// this source code (making up part of the VFS interface)
// is copyright 2008 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#ifndef _VFS_MESSAGES_H
#define _VFS_MESSAGES_H

#include "sys/types.h"
#include "sys/cap.h"

// What every packet that VFS is sent (or sends) starts with
typedef struct vfs_packet_s {
	u32 type;
	u32 data_length; // how much there is after this header
} vfs_packet;

#endif
