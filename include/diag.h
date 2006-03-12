// Debug functions and error functions
#ifndef user_diag_h
#define user_diag_h

#include "os.h"
#include "stdio.h"

#ifdef __cplusplus
extern "C" {
#endif

// The functions to use from here are:
//  printf(x,...) should work nicely (except for missing format codes): it
//    writes to stdout, the process's console (console/console.h has print)
//  debug(x, ...) - prints if debug mode is on
//  warning(x, ...) - just like print at the moment
//  error(x, ...) - prints the message (on the debug port too) and then exits the thread
//  assert(b) - in debug mode, prints an error if b is false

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

int printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
#define dprintf printf
int e9_print(const char *string); // straight to the debug port (bochs/qemu port 0xe9)
void printf_bochs(const char *format, ...) __attribute__((format(printf, 1, 2))); // printf to the debug port

#define error(str, ...) ({printf_bochs(str, ##__VA_ARGS__); dprintf(str, ##__VA_ARGS__); thread_destroy_self(); })
#define warning dprintf

#ifdef __cplusplus
};
#endif

#endif
