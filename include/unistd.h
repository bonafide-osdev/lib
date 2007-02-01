#ifndef unistd_h
#define unistd_h

#include "sys/types.h"

// (some of POSIX's unistd.h)
pid_t getpid(void);
int isatty(int fildes);
ssize_t write(int fd, const void *buf, size_t count); // (this isn't written yet)

#endif
