#ifndef user_threads_h
#define user_threads_h

#include "sys/types.h"
#include "sys/cap.h"

#ifdef __cplusplus
extern "C" {
#endif

// This takes any number of parameters, so it deliberately has no prototype
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstrict-prototypes"
typedef void (*thread_func)();
#pragma GCC diagnostic pop

// This function creates a thread :-P
// It's a higher-level wrapper on top of the system call
// It either returns a capability for the thread, or 0 if
// the thread couldn't be created for some reason
cap_id create_thread(thread_func func, size_t stack_size, const char * format, ...);

// format is used to find out what parameters to give to the thread
// - use "i" for integer (signed/unsigned) or "p" for pointer.

// For example, if your thread function is declared as:
//    void my_thread(int anInt, char * stuffToPrint, int otherStuff);
// then you can do
//    create_thread(my_thread, 4096, "ipi", 1, "Hello, world!", 42);
// which will start my_thread with 4KB stack as if it had been called:
//    my_thread(1, "Hello, world!", 42);

void exit_thread(void) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif
