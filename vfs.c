#include "os.h"
#include "locks.h"
#include "uvfs.h"

static thread_num vfs = { INVALID_PID, INVALID_TID };
static lock vfs_lock = initial_lock;

thread_num get_vfs(void) {
	grab_lock(&vfs_lock);
	while (vfs.pid == INVALID_PID) {
		vfs = find_ipc_name("VFS");
		release_lock(&vfs_lock);

		i_give_up();

		grab_lock(&vfs_lock);
	}
	release_lock(&vfs_lock);

	return vfs;
}
