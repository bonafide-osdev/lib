#include "diag.h"
#include "console.h"
#include "types.h"
#include "string.h"
#include "os.h"
#include "stdarg.h"
#include "malloc.h"
#include "locks.h"
#include "io.h"

// This will need to be locked
static thread_num console_tn = { INVALID_PID, INVALID_TID };
static lock con_lock = initial_lock;

thread_num get_console(void) {
	return find_ipc_threadsafe("console", &con_lock, &console_tn);
}

// Which console print and printf write to: none yet
console default_console = { NO_CONSOLE };

console *console_create(size_2d c_size, const char *c_name){
	console_vc_create_t c_create;
	console *n_console = malloc(sizeof(console));
	c_create.console_size.x = c_size.x;
	c_create.console_size.y = c_size.y;
	size_t c_name_c = strlen(c_name);

	if (c_name_c > sizeof(c_create.name) - 1)
		c_name_c = sizeof(c_create.name) - 1;
	c_create.name_length = c_name_c;
	memcpy(c_create.name, c_name, c_name_c);
	c_create.name[c_name_c] = '\0';
	send_ipc(get_console(),CODE_console_vc_create,&c_create,sizeof(console_vc_create_t),NULL,0);
	receive_ipc_from(get_console(),NULL,n_console,sizeof(console),NULL,0);
	return n_console;
}

// sets the default console
bool set_default_console(console *d_console){
	if(d_console != NULL){ // they have thier own console
		default_console.id = d_console->id;
	}else{
		size_2d c_size = { 80 , 25 };
		console *n_console = console_create(c_size,"");
		if(n_console->id == NO_CONSOLE){
			free(n_console);
			return false;
		}
		default_console.id = n_console->id;
		free(n_console);
	}
	return true;
}

// A key from the default console's queue, 0 if there is none yet
int getchar(void){
	int temp;
	u32 code;
	if(default_console.id == NO_CONSOLE){
		if(!set_default_console(NULL)){
			return -1; // no console
		}
	}
	do
	{
		send_ipc(get_console() , CODE_console_get, &default_console.id , sizeof(int) , NULL , 0);
		receive_ipc_from(get_console() , &code , &temp , sizeof(int) , NULL ,  0 );
	} while (!temp);
	return temp;
}

// Send a string to the console, cut to fit one message
void print(console *con, const char *string){
	size_t data_length = strlen(string);

	if (data_length > CONSOLE_MESSAGE_MAX - sizeof(console_print_t) - 1)
		data_length = CONSOLE_MESSAGE_MAX - sizeof(console_print_t) - 1;

	size_t size = sizeof(console_print_t) + data_length + 1;
	console_print_t *msg = malloc(size);
	msg->to.id = con->id;
	msg->data_length = data_length;
	memcpy(msg->data, string, data_length);
	msg->data[data_length] = '\0';

	// Send the string off to the console process
	// Make sure we don't print in the middle of another process
	// while it's between two print calls
	//grab_startup_lock();
	send_ipc(get_console(), CODE_console_print, msg, size, NULL, 0);
	//release_startup_lock();

	free(msg);
}

int printf(const char *format, ...){
	if(default_console.id == NO_CONSOLE){
		if(!set_default_console(NULL)){
			return -1; // no console
		}
	}

	// I hope that's OK :-S (print cuts it to fit a message)
	char *buf = malloc(4096);
	va_list args;
	va_start(args, format);
	int result = vsnprintf(buf, 4096, format, args);
	va_end(args);
	print(&default_console, buf);
	free(buf);
	return result;
}

// The port is claimed on first use: most modules never print here
int e9_print(const char *string){
	static bool grabbed = false;
	if(!grabbed){
		grab_ioports(0xe9, 1);
		grabbed = true;
	}
	while(*string) {
		outportb(0xe9,*string);
		string++;
	}
	return 0;
}

/* Only for debugging purpose */
void printf_bochs (const char *format, ...) {

	char *buf = malloc(1024);
	if (buf == NULL) return;

	va_list args;
	va_start(args, format);
	vsnprintf(buf, 1024, format , args);
	e9_print(buf);
	va_end(args);
	free(buf);
}
