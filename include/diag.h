// Debug functions and error functions
#include "console.h"
#ifndef user_diag_h
#define user_diag_h

#include "os.h"

#ifdef __cplusplus
extern "C" {
#endif

// The functions to use from here are:
//  print(console,x, ...) - works like printf (but with less format codes at the moment)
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

#ifdef DEBUG
#define debug printf
#define assert_strify(x) #x
#define assert(cond) ((cond) ? (void)0 : error("Assertion failed at file " __FILE__ " line %d: %s", __LINE__, #cond))
#else
#define debug(...) do {} while(0)
#define assert(cond) ((void)0)
#endif
	
int printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
void print(console *con, const char * string, ...) __attribute__((format(printf, 2, 3)));
thread_num get_console(void) __attribute__((pure));

int getchar(void); // seemed like an OK place to put this for now

#define error(str, ...) ({printf(str, ##__VA_ARGS__); exit_thread_sys(); })
#define warning printf

#ifdef __cplusplus
};
#endif

#endif
