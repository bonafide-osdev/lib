// console controls

#include "types.h"
#include "thing/libthing.h"

#ifndef user_console_h
#define user_console_h

#ifdef __cplusplus
extern "C" {
#endif

typedef struct size_2d_s {
	u32 x;
	u32 y;
} size_2d;

typedef struct console_s {
	u32 id;
} console;

#define CODE_base (0x100)

#define CODE_console_device_register (CODE_base + 10)
#define CODE_console_device_control (CODE_base + 11)
#define CODE_console_device_auth (CODE_base + 12)

#define CODE_console_print (CODE_base + 20)
#define CODE_console_get (CODE_base + 21)
#define CODE_keypress (CODE_base + 22)
#define CODE_phys_print (CODE_base + 23)
#define CODE_move_cursor (CODE_base + 24)

#define CODE_console_vc_create (CODE_base + 30)
#define CODE_console_vc_destroy (CODE_base + 31)

// A console id that names no console
#define NO_CONSOLE ((u32)-1)

#define CODE_connect_console (CODE_base + 40)

#define VC_base (0x200) // outbound messages

#define VC_authorized (VC_base + 10) // login confirmed
#define VC_not_authorized (VC_base + 11) // login failed

#define VC_dev_control_list (VC_base + 20) // list of virtual consoles
#define VC_dev_control_change (VC_base + 21) // change of virtual console
#define VC_dev_move_cur	(VC_base + 22) // moved the cursor

typedef struct console_device_register_s // code = CODE_console_device_register
{
	size_2d max_size; // biggest size we can possibly display
	u16 id; // drivers can handle multiple devices if needed
	// uh...what else does it need?
} console_device_register_t;

typedef struct console_device_change_s // outbound force of vcon change
{
	size_2d size; 	// vcon size
	size_2d curr;	// current cursor location
	u32 id;		// vcon id
	char *dis_buff;	// display buffer (shared mem)
	int devid;	// which device it connects to
} console_device_change_t;

typedef struct console_device_control_s // code = CODE_console_device_control
{
	enum { console_control_list, console_control_change } function;
	u16 id; // device id
	u32 value; // for list this is wether or not to match just the user, for change it has to be set to the vconsole id 
} console_device_control_t;

typedef struct console_device_auth_s // code = CODE_console_device_auth
{
	u16 id; // device id
	char uname[30]; // username
	char passw[70]; // password
} console_device_auth_t;

typedef struct console_print_s // code = CODE_console_print
{
	console to; // what console this belongs too
	u16 data_length; // how much data is there
	char data[];
} console_print_t;

// The largest message the console takes
#define CONSOLE_MESSAGE_MAX 4096

typedef struct console_keypress_s { // code = CODE_keypress
	int did; // device id
	unsigned char key; // keycode
} console_keypress_t;

typedef struct console_vc_create_s // code = CODE_console_vc_create
{
	size_2d console_size;
	u8 name_length;
	char name[80];
} console_vc_create_t;

struct vcon_list { // used to list virtual consoles
	u32 id;
	char uname[30]; // username
};

typedef struct console_phys_print_s { // tells the physical console to update too
	u16 did; // device id
	int length; // length of data
	char data[]; // data to print
} console_phys_print_t;

typedef struct console_cursor_update_s { // tells console the new cursor location
	u16 did; // what device
	size_2d loc; // new location
} console_cursor_update_t;

typedef struct console_cursor_move_s { // tells console where to place the cursor
	console to; // what console
	size_2d loc; // new location
} console_cursor_move_t;

// new vconsoles (the good and advanced ver) functions
console *console_create(size_2d c_size, const char *c_name);
// sets the console print and stdio use (NULL: make a new one)
bool set_default_console(console *d_console);
console * get_default_console(void);	// made the first time it's needed; NULL if it can't be
thread_num get_console(void) __attribute__((pure));	// the console process
void grab_console(void);	// (they do nothing: svn r698)
void release_console(void);

void print(console *con, const char *string);	// cut to fit one message
int getchar_console(console * c);	// waits for a key

// The console as a libthing thing (svn r696), which stdio's stdin, stdout and
// stderr are: c can be NULL here, to use the default console.
thing * console_to_thing(console * c);
console * thing_to_console(thing * t);

#ifdef __cplusplus
};
#endif

#endif
