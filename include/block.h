#ifndef user_block_h
#define user_block_h

#include "types.h"

// What a file system asks a block device driver for
struct block_request{
	u32 did;
	u32 sector;		/* the first sector */
	u32 nbsector;	/* how many sectors */
};


#define CODE_disk_read		0x100
#define CODE_disk_write		0x101


#endif
