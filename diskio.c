#include "diskio.h"
#include "block.h"

// This function was taken out of fs/ext2/main.c because of its general purpose usefulness
// (the device driver answers with code 1 when it has read the sectors)
bool disk_read(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects){

	u32 code;
	struct block_request diskrequest;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = buffer;	/* (only meaningful to a driver in the same process) */

	send_ipc(device_handler, CODE_disk_read, &diskrequest, sizeof(struct block_request), NULL, 0);

	// (the reply can come from any of the driver's threads)
	device_handler.tid = INVALID_TID;
	receive_ipc_from(device_handler, &code, buffer, (numsects * 512), NULL, 0);

	return code == 1;
}

// I will write once I know the syntax of a device write command
bool disk_write(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects){
	u32 code;
	struct block_request diskrequest;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = buffer;

	send_ipc(device_handler, CODE_disk_write, &diskrequest, sizeof(struct block_request), NULL, 0);
	send_ipc(device_handler, 0, buffer, numsects*512,NULL,0);
	device_handler.tid = INVALID_TID;
	receive_ipc_from(device_handler, &code, NULL, 0, NULL, 0);

	return code == 1;
}
