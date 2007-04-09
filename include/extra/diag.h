// Debug functions and error functions
#ifndef user_diag_h
#define user_diag_h

#include "sys/os.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// (printf, from stdio.h, writes to the debug port, which bochs and qemu print.
// assert is in assert.h)
//  debug(x, ...) - prints if debug mode is on
//  warning(x, ...) - just like printf at the moment
//  error(x, ...) - prints the message and then ends the thread

#ifndef NDEBUG
#define debug printf
#else
#define debug(...) do {} while(0)
#endif

#define error(str, ...) ({printf(str, ##__VA_ARGS__); thread_destroy_self(); })
#define warning printf

#ifdef __cplusplus
};
#endif

#endif
