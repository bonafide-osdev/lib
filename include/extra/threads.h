#ifndef user_threads_h
#define user_threads_h

#include "sys/types.h"
#include "sys/cap.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*thread_func)(void *);

// This function creates a thread :-P
// It's a higher-level wrapper on top of the system call
// It either returns a capability for the thread, or 0 if
// the thread couldn't be created for some reason
// The thread calls func(param), and ends when that returns.
cap_id create_thread(thread_func func, void * param, size_t stack_size);

void exit_thread(void) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif
