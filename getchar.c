#include "os.h"
#include "diag.h"

static thread_num __attribute__((unused)) keyb = { INVALID_PID, INVALID_TID };	// for the getchar below
 
// conflicts with stdio.h
/*int getchar(void)
{
	char buf;
	
	// Look for keyb process
	while (keyb.pid == INVALID_PID) {
		keyb = find_ipc_name("keyb");
		i_give_up();
	}
	
	send_ipc(keyb, 0, NULL, 0, NULL, 0);
	receive_ipc_from(keyb, NULL, &buf, 1, NULL, 0);
	return buf;
}*/
