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

#include "os.h"

#ifdef __cplusplus
extern "C" {
#endif

// Wrapper for IPC functions that ask the selected device to read or write
// (true if it did: svn r719 moved them here from diskio.h)
bool disk_read(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects);
bool disk_write(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects);

#ifdef __cplusplus
}
#endif

#endif
