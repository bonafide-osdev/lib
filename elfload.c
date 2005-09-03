#include "os.h"
#include "string.h"
#include "elfload.h"
#include "diag.h"
#include "locks.h"

static pid_t elfload_pid = INVALID_PID;
static lock elfload_ipc_lock = initial_lock;

static pid_t get_elfloader(void) {
	return find_ipc_threadsafe("ELFloader", &elfload_ipc_lock, &elfload_pid);
}

// Sends the size of an image or file name with code, then the thing itself;
// returns what the loader says to that
static u32 elfload_request(u32 code, const void *data, unsigned int size, pid_t *new_process)
{
	struct ipc_mesg ipc_out = { .to = get_elfloader(), .message = code,
		.copy_data = &size, .copy_length = sizeof(size) };
	struct ipc_mesg ipc_in = { .message = CODE_ELF_FAIL };
	
	/* Start load sequence */
	send_ipc(&ipc_out, &ipc_in);
	if(ipc_in.message != CODE_ELF_ACK)
		return ipc_in.message;
	
	ipc_out.message = 0;
	ipc_out.copy_data = (void *)data;	/* (send_ipc only reads it) */
	ipc_out.copy_length = size;
	ipc_in.message = CODE_ELF_FAIL;
	ipc_in.copy_data = new_process;
	ipc_in.copy_length = sizeof(pid_t);
	send_ipc(&ipc_out, &ipc_in);
	
	/* Did it work? */
	return ipc_in.message;
}

int elfload_ipc(const char *image, unsigned int size, pid_t *new_process)
{
	return elfload_request(CODE_ELF_LOAD_IPC, image, size, new_process);
}

int elfload_disk(const char *fname, pid_t *new_process)
{
	return elfload_request(CODE_ELF_LOAD_VFS, fname, strlen(fname), new_process);
}
