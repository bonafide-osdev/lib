#include "os.h"
#include "string.h"
#include "elfload.h"
#include "diag.h"

static thread_num elfloader = { INVALID_PID, INVALID_TID };

static inline void get_elfloader(void)
{
	if(elfloader.pid != INVALID_PID)
		return;
	
	do {
		elfloader = find_ipc_name("ELFloader");
		yield();
	} while (elfloader.pid == INVALID_PID);
}


int elfload_ipc(const char *image, unsigned int size, thread_num *new_process)
{
	u32 code;
	
	get_elfloader();
	
	/* Start load sequence */
	send_ipc(elfloader, CODE_ELF_LOAD_IPC, &size, sizeof(size), NULL, 0);
	receive_ipc_from(elfloader, &code, NULL, 0, NULL, 0);
	if(code != CODE_ELF_ACK)
		return code;
	
	/* Send the image off */
	send_ipc(elfloader, 0, (void *)image, size, NULL, 0);	/* (send_ipc only reads it) */
	
	/* Did it work? */
	receive_ipc_from(elfloader, &code, new_process, sizeof(thread_num), NULL, 0);
	if(code != CODE_ELF_OK)
		return code;
	
	return CODE_ELF_OK;
}

int elfload_disk(const char *fname, thread_num *new_process)
{
	u32 code;
	unsigned int size = strlen(fname);
	get_elfloader();
	
	/* Start load sequence */
	send_ipc(elfloader, CODE_ELF_LOAD_VFS, &size, sizeof(size), NULL, 0);
	receive_ipc_from(elfloader, &code, NULL, 0, NULL, 0);
	if(code != CODE_ELF_ACK)
		return code;
	
	/* Send the filename off */
	send_ipc(elfloader, 0, (void *)fname, size, NULL, 0);	/* (send_ipc only reads it) */
	
	/* Did it work? */
	receive_ipc_from(elfloader, &code, new_process, sizeof(thread_num), NULL, 0);
	if(code != CODE_ELF_OK)
		return code;
	
	return CODE_ELF_OK;
}
