#ifndef user_block_h
#define user_block_h

#include "types.h"

#define CODE_disk_read		0x100
#define CODE_disk_write		0x101

// What a file system asks a block device driver for
struct block_request{
	u32						did;
	/* REMOVE ME: change this to 'unsigned long long' so it be can used
	 * on large disks (GaLi) */
	unsigned long long	sector;		/* the first sector */
	u32						nbsector;	/* how many sectors */
	char						*buffer;		/* Where we are going to store data */
};




#endif
