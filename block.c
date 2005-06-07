// Reading and writing a block device (svn r719 moved them here from diskio.c)
#include "block.h"

// This function was taken out of fs/ext2/main.c because of its general purpose usefulness
// (the device driver answers with code 1 when it has read the sectors)
bool disk_read(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects){

	u32 code;
	struct block_request diskrequest;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = NULL;	/* (the sectors come back in the answer) */

	send_ipc(device_handler, CODE_disk_read, &diskrequest, sizeof(struct block_request), NULL, 0);

	// (the reply can come from any of the driver's threads)
	device_handler.tid = INVALID_TID;
	receive_ipc_from(device_handler, &code, buffer, (numsects * 512), NULL, 0);

	return code == 1;
}

// (the driver answers with code 1 when it has written the sectors)
bool disk_write(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects){
	u32 code;
	struct block_request diskrequest;
	size_t size = numsects * 512;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = NULL;

	// The data follows the request, copied (svn r723: it was shared memory)
	send_ipc(device_handler, CODE_disk_write, &diskrequest, sizeof(struct block_request), NULL, 0);
	send_ipc(device_handler, 0, buffer, size, NULL, 0);

	device_handler.tid = INVALID_TID;
	receive_ipc_from(device_handler, &code, NULL, 0, NULL, 0);

	return code == 1;
}
