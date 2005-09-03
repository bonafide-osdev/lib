// Reading and writing a block device (svn r719 moved them here from diskio.c)
#include "block.h"

// This function was taken out of fs/ext2/main.c because of its general purpose usefulness
// (the device driver answers with code 1 when it has read the sectors)
bool disk_read(char *buffer, pid_t device_handler, u32 did, unsigned long long sector, u32 numsects){

	struct block_request diskrequest;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = NULL;	/* (the sectors come back in the answer) */

	struct ipc_mesg ipc_out = { .to = device_handler, .message = CODE_disk_read,
		.copy_data = &diskrequest, .copy_length = sizeof(struct block_request) };
	struct ipc_mesg ipc_in = { .copy_data = buffer, .copy_length = numsects * 512 };
	send_ipc(&ipc_out, &ipc_in);

	return ipc_in.message == 1;
}

// (the driver answers with code 1 when it has written the sectors)
bool disk_write(char *buffer, pid_t device_handler, u32 did, unsigned long long sector, u32 numsects){
	struct block_request diskrequest;
	size_t size = numsects * 512;

	diskrequest.did      = did;
	diskrequest.sector   = sector;
	diskrequest.nbsector = numsects;
	diskrequest.buffer   = NULL;

	// The data follows the request, copied (svn r723: it was shared memory)
	struct ipc_mesg ipc_out = { .to = device_handler, .message = CODE_disk_write,
		.copy_data = &diskrequest, .copy_length = sizeof(struct block_request) };
	reply_ipc(&ipc_out); // (doesn't wait: the answer comes after the data)

	struct ipc_mesg ipc_in = { .copy_length = 0 };
	ipc_out.message = 0;
	ipc_out.copy_data = buffer;
	ipc_out.copy_length = size;
	send_ipc(&ipc_out, &ipc_in);

	return ipc_in.message == 1;
}
