// console controls

#include "types.h"

#ifndef user_console_h
#define user_console_h

#ifdef __cplusplus
extern "C" {
#endif

struct size {
	u16 x;
	u16 y;
};

typedef struct console_s {
	u32 id;
} console;

#define CODE_base (0x434F4E00)
#define CODE_console_device_register (CODE_base + 1)
#define CODE_console_print (CODE_base + 2)
#define CODE_console_vc_create (CODE_base + 3)

typedef struct console_device_register_s // code = CODE_console_device_register
{
	// uh...what does it need?
} console_device_register_t;

typedef struct console_print_s // code = CODE_console_print
{
	// do we want to be passed a vc number too?
	char data[4096];
} console_print_t;

typedef struct console_vc_create_s // code = CODE_console_vc_create
{
	int switch_to;
	struct size console_size;
	int name_length;
	char name[80];
} console_vc_create_t;

typedef struct console_vc_create_reply_s // code = CODE_console_vc_create
{
	console console_id; // nonzero on success
} console_vc_create_reply_t;

// old things just for a bit (until everything is fixed)
void grab_console(void);
void release_console(void);

#ifdef __cplusplus
};
#endif

#endif
