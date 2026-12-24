/* A set of system calls that only talks to the kernel. What's written to stdout
 * and stderr goes to the debug port, and files.c does files. */

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include "extra/program_io.h"
#include "extra/stdio_hooks.h"
#include "sys/os.h"

#include "files.h"
#include "libc-syscalls.h"

static bool is_open(int fd)
{
	return fd >= 0 && fd <= 2;
}

static int fail(int *error, int reason)
{
	*error = reason;
	return -1;
}

static int fs_close(int *error, int fd)
{
	return file_close(error, fd);
}

/* (the kernel can't be told the status. Whoever started it can) */
static __attribute__((noreturn)) void fs_exit(int status)
{
	__program_ended(status);
	process_exit();
}

static int fs_fcntl(int *error, int fd, int flag, int arg)
{
	if (!is_open(fd))
		return file_fcntl(error, fd, flag, arg);
	if (flag == F_GETFL)
		return O_RDWR;
	return (flag == F_GETFD || flag == F_SETFD) ? 0 : fail(error, EINVAL);
}

static int fs_fstat(int *error, int fd, struct stat *pstat)
{
	if (!is_open(fd))
		return file_fstat(error, fd, pstat);
	memset(pstat, 0, sizeof(*pstat));
	pstat->st_mode = S_IFCHR;
	return 0;
}

static int fs_getpid(int *error)
{
	(void)error;
	return 1; /* (all that a program can see is itself) */
}

/* The kernels count hundredths of a second from the start of year 0 (in the
 * Gregorian calendar), by the CMOS clock: there are no time zones */
#define DAYS_TO_1970 719528LL

static int fs_gettimeofday(int *error, struct timeval *v, struct timezone *z)
{
	u64 now;
	if (!get_time(&now))
		return fail(error, EIO);
	if (v != NULL) {
		v->tv_sec = (time_t)(now / 100) - DAYS_TO_1970 * 24 * 60 * 60;
		v->tv_usec = now % 100 * 10000;
	}
	if (z != NULL)
		memset(z, 0, sizeof(*z));
	return 0;
}

/* (so that stdout is written a line at a time) */
static int fs_isatty(int *error, int fd)
{
	if (is_open(fd))
		return 1;
	*error = file_is_open(fd) ? ENOTTY : EBADF;
	return 0;
}

static int fs_kill(int *error, int pid, int sig)
{
	if (pid != fs_getpid(error))
		return fail(error, ESRCH);
	if (sig != 0)
		fs_exit(128 + sig); /* (raise has called its handler, if it has one) */
	return 0;
}

static int fs_link(int *error, const char *old, const char *new)
{
	(void)old;
	(void)new;
	return fail(error, ENOENT);
}

static off_t fs_lseek(int *error, int fd, off_t pos, int whence)
{
	return is_open(fd) ? fail(error, ESPIPE) : file_lseek(error, fd, pos, whence);
}

static int fs_open(int *error, const char *name, int flags, int mode)
{
	(void)mode;
	return file_open(error, name, flags);
}

static const stdio_hooks *hooks = NULL, *first_hooks = NULL;

void __libc_set_stdio(const stdio_hooks *h)
{
	hooks = (h != NULL) ? h : first_hooks;
}

void __libc_set_first_stdio(const stdio_hooks *h)
{
	hooks = first_hooks = h;
}

static char unread[256]; /* what's been put back */
static size_t unread_length;
static pthread_mutex_t unread_lock = PTHREAD_MUTEX_INITIALIZER;

static size_t take_unread(void *data, size_t max)
{
	pthread_mutex_lock(&unread_lock);
	const size_t length = (max < unread_length) ? max : unread_length;
	memcpy(data, unread, length);
	unread_length -= length;
	memmove(unread, unread + length, unread_length);
	pthread_mutex_unlock(&unread_lock);
	return length;
}

void __libc_unread(const void *data, size_t length)
{
	pthread_mutex_lock(&unread_lock);
	const size_t room = sizeof(unread) - unread_length;
	length = (length < room) ? length : room;
	memcpy(unread + unread_length, data, length);
	unread_length += length;
	pthread_mutex_unlock(&unread_lock);
}

int __libc_try_read(void *data, size_t max)
{
	if (hooks == NULL || hooks->try_read == NULL)
		return -1;
	const size_t length = take_unread(data, max);
	return (length > 0) ? length : hooks->try_read(data, max);
}

static ssize_t fs_read(int *error, int fd, void *buf, size_t count)
{
	if (fd != 0)
		return file_read(error, fd, buf, count);
	const size_t length = take_unread(buf, count);
	if (length > 0)
		return length;
	return hooks ? hooks->read(buf, count) : 0; /* (0: the end of it) */
}

static int fs_stat(int *error, const char *file, struct stat *pstat)
{
	return file_stat(error, file, pstat);
}

static clock_t fs_times(int *error, struct tms *buf)
{
	(void)buf;
	return fail(error, ENOSYS); /* (the kernel doesn't say) */
}

static int fs_unlink(int *error, const char *file)
{
	return file_unlink(error, file);
}

/* To where __libc_set_stdio says. Or to wherever the kernel's debug output goes, if that's the screen too. Or to the
 * debug port, which bochs and qemu print. In one instruction, so that
 * two programs' lines are less likely to be mixed up */
static ssize_t fs_write(int *error, int fd, const void *buf, size_t count)
{
	if (fd != 1 && fd != 2)
		return file_write(error, fd, buf, count);
	if (hooks && hooks->write(buf, count))
		return count;
#ifdef OUT_SCREEN
	for (size_t i = 0; i < count; i++)
		debug_char(((const char *)buf)[i]);
#else
	const void *from = buf;
	size_t left = count;
	__asm__ volatile("rep outsb" : "+S"(from), "+c"(left) : "d"((u16)0xe9) : "memory");
#endif
	return count;
}

const struct _syscalls _freestanding_syscalls = {
	.close = fs_close,
	.exit = fs_exit,
	.fcntl = fs_fcntl,
	.fstat = fs_fstat,
	.getpid = fs_getpid,
	.gettimeofday = fs_gettimeofday,
	.isatty = fs_isatty,
	.kill = fs_kill,
	.link = fs_link,
	.lseek = fs_lseek,
	.open = fs_open,
	.read = fs_read,
	.stat = fs_stat,
	.times = fs_times,
	.unlink = fs_unlink,
	.write = fs_write,
};
