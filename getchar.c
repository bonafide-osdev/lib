#include "os.h"
#include "diag.h"

static thread_num __attribute__((unused)) console_ipc = { INVALID_PID, INVALID_TID };	// for the getchar below
 
// conflicts with stdio.h
/*int getchar(void)
{
	char buf;
	
	// Look for console process
	while (console_ipc.pid == INVALID_PID) {
		console_ipc = find_ipc_name("console");
		i_give_up();
	}
	
	send_ipc(console_ipc, 0, NULL, 0, NULL, 0);
	receive_ipc_from(console_ipc, NULL, &buf, 1, NULL, 0);
	return buf;
}*/
