/* Choose the freestanding system calls for now (because that's the only set
 * we have). A program can override this by defining _syscalls itself: that's
 * why it's in a file of its own. */

#include "libc-syscalls.h"

const struct _syscalls *_syscalls = &_freestanding_syscalls;
