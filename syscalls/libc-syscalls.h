/* The system calls that newlib needs (its libc/sys.tex says what they do) */

#ifndef libc_syscalls_h
#define libc_syscalls_h

#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/stat.h>

/* error is where to put the reason that one has failed */
struct _syscalls {
	int (*close)(int *error, int fd);
	void (*exit)(int status) __attribute__((noreturn));
	int (*fcntl)(int *error, int fd, int flag, int arg);
	int (*fstat)(int *error, int fd, struct stat *pstat);
	int (*getpid)(int *error);
	int (*gettimeofday)(int *error, struct timeval *v, struct timezone *z);
	int (*isatty)(int *error, int fd);
	int (*kill)(int *error, int pid, int sig);
	int (*link)(int *error, const char *old, const char *new);
	off_t (*lseek)(int *error, int fd, off_t pos, int whence);
	int (*open)(int *error, const char *name, int flags, int mode);
	ssize_t (*read)(int *error, int fd, void *buf, size_t count);
	int (*stat)(int *error, const char *file, struct stat *pstat);
	clock_t (*times)(int *error, struct tms *buf);
	int (*unlink)(int *error, const char *file);
	ssize_t (*write)(int *error, int fd, const void *buf, size_t count);
};

/* The current set of system calls */
extern const struct _syscalls *_syscalls;

/* Those that only need the kernel */
extern const struct _syscalls _freestanding_syscalls;

#endif
