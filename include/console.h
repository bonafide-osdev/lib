// console controls

#include "types.h"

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
#define CODE_console_device_register (CODE_base + 1)
#define CODE_console_print (CODE_base + 2)
#define CODE_console_vc_create (CODE_base + 3)

typedef struct console_device_register_s // code = CODE_console_device_register
{
	size_2d max_size; // biggest size we can possibly display
	u16 id; // drivers can handle multiple devices if needed
	// uh...what else does it need?
} console_device_register_t;

typedef struct console_print_s // code = CODE_console_print
{
	console to; // what console this belongs too
	u16 data_length; // how much data is there
	char data[];
} console_print_t;

// The largest message the console takes
#define CONSOLE_MESSAGE_MAX 4096

typedef struct console_vc_create_s // code = CODE_console_vc_create
{
	size_2d console_size;
	u8 name_length;
	char name[80];
} console_vc_create_t;

// A console id that names no console
#define NO_CONSOLE ((u32)-1)

// new vconsoles (the good and advanced ver) functions
console *console_create(size_2d c_size, const char *c_name);
// sets the console print and printf use (NULL: make a new one)
bool set_default_console(console *d_console);

#ifdef __cplusplus
};
#endif

#endif
