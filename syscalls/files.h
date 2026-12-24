/* The system calls that are for files (see libc-syscalls.h) */

#ifndef files_h
#define files_h

#include <sys/types.h>
#include <sys/stat.h>
#include "sys/types.h"

bool file_is_open(int fd); /* is it one of ours ? */
int file_open(int *error, const char *name, int flags);
int file_close(int *error, int fd);
ssize_t file_read(int *error, int fd, void *buf, size_t count);
ssize_t file_write(int *error, int fd, const void *buf, size_t count);
int file_unlink(int *error, const char *name);
int file_fcntl(int *error, int fd, int what, int arg);
off_t file_lseek(int *error, int fd, off_t pos, int whence);
int file_stat(int *error, const char *path, struct stat *pstat);
int file_fstat(int *error, int fd, struct stat *pstat);

#endif
