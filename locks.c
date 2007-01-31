#include "extra/locks.h"
#include "os/os.h"
#include "extra/diag.h"
#include <string.h>

void grab_lock(lock * l) {
	// Atomic exchange; give up our time slice while someone else holds it
	while (__sync_lock_test_and_set(l, 1))
		yield();
}

// Be careful. exit_thread (threads.c) has to reset a lock by setting its value to 0
// (it can't call release_lock because at that point it doesn't have a stack).
void release_lock(lock * l) {
	*(volatile lock *)l = 0;
}

//static lock * startup_lock = NULL;
//static int count = 0;

/*void grab_startup_lock() {
	// Map in the lock as shared memory
	if (!startup_lock) {
		// Find the lock process
		proc_thread_id lock_process;

		do lock_process = find_ipc_name("lock");
		while (lock_process.pid == INVALID_PID);

		send_ipc(lock_process, 0, NULL, 0, NULL, 0);
		// Now get an IPC from them
		startup_lock = virt_alloc(sizeof(lock));
		if (!startup_lock)
			error("No memory for startup_lock\n");

		receive_ipc_from(lock_process, NULL, NULL, 0, (void *)startup_lock, sizeof(lock));
	}

	if (count == 0)
		grab_lock(startup_lock);

	count++;
}

void release_startup_lock(void) {
	count--;

	if (count == 0)
		release_lock(startup_lock);
} */

/* (the kernel has no IPC names any more)
pid_t find_ipc_threadsafe(const char * name, lock * l, pid_t * store) {
	grab_lock(l);
	
	while(*store == INVALID_PID) {
		*store = find_ipc_name(name);
		
		if(*store == INVALID_PID) yield();
	}
	
	release_lock(l);
	
	return *store;
}
*/
