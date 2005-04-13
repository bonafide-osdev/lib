#include "os.h"
#include "locks.h"
#include "vfs/vfs.h"

static thread_num vfs_tn = { INVALID_PID, INVALID_TID };
static lock vfs_lock = initial_lock;

thread_num get_vfs(void) {
	return find_ipc_threadsafe("VFS", &vfs_lock, &vfs_tn);
}
