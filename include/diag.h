// Debug functions and error functions
#include "console.h"
#ifndef user_diag_h
#define user_diag_h

#include "os.h"
#include "stdio.h"

#ifdef __cplusplus
extern "C" {
#endif

// The functions to use from here are:
//  print(console,x) - sends the string x to a console
//  printf(x,...) should work nicely (except for missing format codes)
//  debug(x, ...) - prints if debug mode is on
//  warning(x, ...) - just like print at the moment
//  error(x, ...) - prints the message and then exits the thread
//  assert(b) - in debug mode, prints an error if b is false
//  get_console() - return the thread_num of the console process

// These functions actually send an IPC to console.bin.
// So that needs to be loaded by GRUB (it will wait for it to start).
// As long as it's not deleted from the SUBDIRS line in user/Makefile,
// it should be fine.

#ifndef NDEBUG
#define debug printf
#define assert_strify(x) #x
#define assert(cond) do{if(!(cond)){ error("Assertion failed at file " __FILE__ " line %d: %s", __LINE__, #cond);}} while(0)
#else
#define debug(...) do {} while(0)
#define assert(cond) ((void)0)
#endif
	
/* conficting with stdio.h */
int printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
#define dprintf printf
void print(console *con, const char *string);
int e9_print(const char *string); // straight to the debug port (bochs/qemu port 0xe9)
void printf_bochs(const char *format, ...) __attribute__((format(printf, 1, 2))); // printf to the debug port
thread_num get_console(void) __attribute__((pure));

/* dragon88: dunno who put this here, but it's conflicting with stdio. Leave it uncommented */
#ifndef getchar	// stdio.h's getchar() macro is fgetc(stdin)
int getchar(void); // seemed like an OK place to put this for now
#endif

#define error(str, ...) ({dprintf(str, ##__VA_ARGS__); exit_thread_sys(); })
#define warning dprintf

#ifdef __cplusplus
};
#endif

#endif
