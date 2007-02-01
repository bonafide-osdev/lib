// Debug functions and error functions
#ifndef user_diag_h
#define user_diag_h

#include "sys/os.h"
#include "stdio.h"

#ifdef __cplusplus
extern "C" {
#endif

// The functions to use from here write to the debug port, which bochs and qemu
// print (0xe9). They don't need any other program to be running:
//  debug_printf(x, ...) - printf (stdio.h's writes to the console)
//  debug_puts(x) - puts, and debug_putchar(c) - putchar
//  debug(x, ...) - prints if debug mode is on
//  warning(x, ...) - just like debug_printf at the moment
//  error(x, ...) - prints the message and then ends the thread
// (assert is in assert.h)

int debug_putchar(int c);
int debug_puts(const char *string);
int debug_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

#ifndef NDEBUG
#define debug debug_printf
#else
#define debug(...) do {} while(0)
#endif

#define error(str, ...) ({debug_printf(str, ##__VA_ARGS__); thread_destroy_self(); })
#define warning debug_printf

#ifdef __cplusplus
};
#endif

#endif
