#include "os.h"
#include "locks.h"
#include "vfs/vfs.h"

static pid_t vfs_p = INVALID_PID;
static lock vfs_lock = initial_lock;

pid_t get_vfs(void) {
	return find_ipc_threadsafe("VFS", &vfs_lock, &vfs_p);
}
