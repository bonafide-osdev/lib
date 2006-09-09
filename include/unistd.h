#ifndef unistd_h
#define unistd_h

#include "os/types.h"

// (the parts of POSIX's unistd.h written so far)
pid_t getpid(void);
int isatty(int fildes);

#endif
