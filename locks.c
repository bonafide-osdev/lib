#include "locks.h"
#include "os.h"

void grab_lock(lock * l) {
	// Atomic exchange; give up our time slice while someone else holds it
	while (__sync_lock_test_and_set(l, 1))
		i_give_up();
}

// Be careful. threads_helper.s has to reset a lock by setting its value to 0
// (it can't call release_lock because at that point it doesn't have a stack).
void release_lock(lock * l) {
	*l = 0;
}
