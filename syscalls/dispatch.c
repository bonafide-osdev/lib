/* The system calls as newlib calls them. (r is where its errno is) */

#include <reent.h>
#include <unistd.h>

#include "extra/file_hooks.h"
#include "libc-syscalls.h"

int _close_r(struct _reent *r, int fd)
{
	return _syscalls->close(&r->_errno, fd);
}

static void (*before_exit)(int status);

void __libc_set_exit(void (*first)(int status))
{
	before_exit = first;
}

void _exit(int status)
{
	if (before_exit != NULL)
		before_exit(status);
	_syscalls->exit(status);
}

int _fcntl_r(struct _reent *r, int fd, int flag, int arg)
{
	return _syscalls->fcntl(&r->_errno, fd, flag, arg);
}

int _fstat_r(struct _reent *r, int fd, struct stat *pstat)
{
	return _syscalls->fstat(&r->_errno, fd, pstat);
}

int _getpid_r(struct _reent *r)
{
	return _syscalls->getpid(&r->_errno);
}

int _gettimeofday_r(struct _reent *r, struct timeval *v, void *z)
{
	return _syscalls->gettimeofday(&r->_errno, v, z);
}

int _isatty_r(struct _reent *r, int fd)
{
	return _syscalls->isatty(&r->_errno, fd);
}

int _kill_r(struct _reent *r, int pid, int sig)
{
	return _syscalls->kill(&r->_errno, pid, sig);
}

int _link_r(struct _reent *r, const char *old, const char *new)
{
	return _syscalls->link(&r->_errno, old, new);
}

_off_t _lseek_r(struct _reent *r, int fd, _off_t pos, int whence)
{
	return _syscalls->lseek(&r->_errno, fd, pos, whence);
}

int _open_r(struct _reent *r, const char *name, int flags, int mode)
{
	return _syscalls->open(&r->_errno, name, flags, mode);
}

_ssize_t _read_r(struct _reent *r, int fd, void *buf, size_t count)
{
	return _syscalls->read(&r->_errno, fd, buf, count);
}

int _stat_r(struct _reent *r, const char *file, struct stat *pstat)
{
	return _syscalls->stat(&r->_errno, file, pstat);
}

clock_t _times_r(struct _reent *r, struct tms *buf)
{
	return _syscalls->times(&r->_errno, buf);
}

int _unlink_r(struct _reent *r, const char *file)
{
	return _syscalls->unlink(&r->_errno, file);
}

_ssize_t _write_r(struct _reent *r, int fd, const void *buf, size_t count)
{
	return _syscalls->write(&r->_errno, fd, buf, count);
}
