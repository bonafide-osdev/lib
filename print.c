#include "diag.h"
#include "console.h"
#include "types.h"
#include "string.h"
#include "os.h"
#include "stdarg.h"
#include "malloc.h"
#include "locks.h"

// This will need to be locked
static thread_num console_tn = { INVALID_PID, INVALID_TID };
static lock print_lock = initial_lock;

thread_num get_console(void) {
	grab_lock(&print_lock);
	while (console_tn.pid == INVALID_PID) {
		console_tn = find_ipc_name("console");
		release_lock(&print_lock);

		i_give_up();

		grab_lock(&print_lock);
	}
	release_lock(&print_lock);

	return console_tn;
}

// The console no longer hands out ownership; these stay until nothing calls them
void grab_console(void){
}

void release_console(void){
}

void print(char const *string, ...){
	// Format a string

	// I hope that's OK :-S
	char * format = (char *)malloc(4096);

	va_list args;
	va_start(args, string);
	vsprintf(format, string, args);
	va_end(args);

	// Send the string off to the console process
	// Make sure we don't print in the middle of another process
	// while it's between two print calls
	//grab_startup_lock();
	send_ipc(get_console(), CODE_console_print, format, 4096, NULL, 0);
	//release_startup_lock();

	free(format);
}
