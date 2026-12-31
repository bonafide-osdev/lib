// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* What programs written for unix call, that BFOS has little to say about. What needs more than libc (such as
 * starting programs, and reading directories) is in libauth and libvfs */

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>
#include <unistd.h>

#include "extra/child_files.h"
#include "extra/file_hooks.h"
#include "sys/os.h"
#include "files.h"

#define PAGE 4096

static int fail(int reason)
{
	errno = reason;
	return -1;
}

/* ---- Time ---- */

/* (a signal doesn't end it early) */
int nanosleep(const struct timespec *how_long, struct timespec *left)
{
	if (how_long->tv_sec < 0 || how_long->tv_nsec < 0 || how_long->tv_nsec >= 1000000000)
		return fail(EINVAL);
	for (time_t days = how_long->tv_sec / 86400; days > 0; days--)
		thread_sleep(86400 * 1000);
	thread_sleep((u32)(how_long->tv_sec % 86400) * 1000 + (how_long->tv_nsec + 999999) / 1000000);
	if (left != NULL)
		*left = (struct timespec){ 0, 0 };
	return 0;
}

unsigned sleep(unsigned seconds)
{
	const struct timespec t = { .tv_sec = seconds };
	nanosleep(&t, NULL);
	return 0;
}

int usleep(useconds_t useconds)
{
	const struct timespec t = { .tv_sec = useconds / 1000000, .tv_nsec = useconds % 1000000 * 1000 };
	return nanosleep(&t, NULL);
}

/* (the time of day is the only clock there is) */
int clock_gettime(clockid_t which, struct timespec *t)
{
	struct timeval now;
	if (which != CLOCK_REALTIME && which != CLOCK_MONOTONIC)
		return fail(EINVAL);
	if (gettimeofday(&now, NULL) < 0)
		return -1;
	*t = (struct timespec){ .tv_sec = now.tv_sec, .tv_nsec = now.tv_usec * 1000 };
	return 0;
}

/* The kernels don't count how much of a processor each program's used, so it's none */
int getrusage(int who, struct rusage *usage)
{
	if (who != RUSAGE_SELF && who != RUSAGE_CHILDREN)
		return fail(EINVAL);
	memset(usage, 0, sizeof(*usage));
	return 0;
}

/* ---- Users and permissions. A user's group has the same number as they do ---- */

uid_t getuid(void) { return __libc_who(); }
uid_t geteuid(void) { return getuid(); }
gid_t getgid(void) { return getuid(); }
gid_t getegid(void) { return getuid(); }

/* (nothing runs as anyone but whoever started it) */
int issetugid(void) { return 0; }

static mode_t mask_now = 022;

mode_t umask(mode_t mask)
{
	return __atomic_exchange_n(&mask_now, mask & 0777, __ATOMIC_RELAXED);
}

u32 __libc_new_mode(u32 mode)
{
	return (mode & 07777) | __atomic_load_n(&mask_now, __ATOMIC_RELAXED) << FILE_UMASK;
}

int chmod(const char *path, mode_t mode)
{
	const int got = __libc_set_mode(path, mode);
	return got < 0 ? fail(-got) : 0;
}

/* (it's called where it really is now) */
int fchmod(int fd, mode_t mode)
{
	char path[FILE_PATH_MAX];
	struct stat s;
	if (fstat(fd, &s) < 0)
		return -1;
	return file_path(fd, path) ? chmod(path, mode) : 0;
}

/* Only the system can give someone else a file. (A group isn't kept: it's always its owner's) */
static int own(const char *path, bool follow, const struct stat *s, uid_t user, gid_t group)
{
	if ((user == s->st_uid || user == (uid_t)-1) && (group == s->st_gid || group == (gid_t)-1))
		return 0;
	if (getuid() != 0)
		return fail(EPERM);
	const int got = (user == (uid_t)-1) ? 0 : __libc_set_owner(path, follow, user);
	return got < 0 ? fail(-got) : 0;
}

int chown(const char *path, uid_t user, gid_t group)
{
	struct stat s;
	return (stat(path, &s) < 0) ? -1 : own(path, true, &s, user, group);
}

int lchown(const char *path, uid_t user, gid_t group)
{
	struct stat s;
	return (lstat(path, &s) < 0) ? -1 : own(path, false, &s, user, group);
}

int fchown(int fd, uid_t user, gid_t group)
{
	char path[FILE_PATH_MAX];
	struct stat s;
	if (fstat(fd, &s) < 0)
		return -1;
	return file_path(fd, path) ? own(path, true, &s, user, group) : 0;
}

int getgroups(int max, gid_t groups[])
{
	if (max > 0)
		groups[0] = getgid();
	return 1;
}

/* (whoever logged in is the only one that a program can ask about) */
static struct passwd *user(void)
{
	static char password[] = "", shell[] = "/tools/bin/sh", root[] = "/", nobody[] = "user";
	static struct passwd p;
	char *name = getenv("USER"), *home = getenv("HOME");
	p = (struct passwd){ .pw_name = (name != NULL) ? name : nobody, .pw_passwd = password, .pw_uid = getuid(), .pw_gid = getgid(),
		.pw_comment = password, .pw_gecos = password, .pw_dir = (home != NULL) ? home : root, .pw_shell = shell };
	return &p;
}

char *getlogin(void) { return user()->pw_name; }
struct passwd *getpwuid(uid_t id) { return (id == getuid()) ? user() : NULL; }

struct passwd *getpwnam(const char *name)
{
	struct passwd *p = user();
	return (strcmp(p->pw_name, name) == 0) ? p : NULL;
}

static struct group *users(void)
{
	static char name[] = "users", password[] = "";
	static char *members[] = { NULL };
	static struct group g;
	g = (struct group){ .gr_name = name, .gr_passwd = password, .gr_gid = getgid(), .gr_mem = members };
	return &g;
}

struct group *getgrgid(gid_t id) { return (id == getgid()) ? users() : NULL; }
struct group *getgrnam(const char *name) { return (strcmp(name, "users") == 0) ? users() : NULL; }

/* (loader started it, as far as it knows) */
pid_t getppid(void) { return 1; }

/* (They only keep when it was changed, and not when it was read) */
static int set_time(const char *path, bool follow, time_t when)
{
	const int got = __libc_set_time(path, follow, when);
	return got < 0 ? fail(-got) : 0;
}

int utimes(const char *path, const struct timeval times[2])
{
	return set_time(path, true, times == NULL ? time(NULL) : times[1].tv_sec);
}

int utimensat(int directory, const char *path, const struct timespec times[2], int flags)
{
	if (directory != AT_FDCWD && path[0] != '/')
		return fail(ENOSYS);
	if (times != NULL && times[1].tv_nsec == UTIME_OMIT)
		return access(path, F_OK);
	const bool now = (times == NULL || times[1].tv_nsec == UTIME_NOW);
	return set_time(path, !(flags & AT_SYMLINK_NOFOLLOW), now ? time(NULL) : times[1].tv_sec);
}

int clock_settime(clockid_t which, const struct timespec *t)
{
	(void)which;
	(void)t;
	return fail(EPERM);
}

/* There aren't any files for devices */
int mknod(const char *path, mode_t mode, dev_t device)
{
	(void)path;
	(void)mode;
	(void)device;
	return fail(EPERM);
}

/* ---- Random numbers ---- */

static u64 read_counter(void)
{
	u32 low, high;
	__asm__ volatile("rdtsc" : "=a"(low), "=d"(high));
	return ((u64)high << 32) | low;
}

/* The processor's own, if it has them (since 2012 or so) */
static bool read_random(u32 *to)
{
	static int has = -1;
	if (has < 0) {
		u32 a = 1, b, c, d;
		__asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
		has = (c >> 30) & 1;
	}
	for (int i = 0; has && i < 10; i++) {
		unsigned char ok;
		__asm__ volatile("rdrand %0; setc %1" : "=r"(*to), "=qm"(ok));
		if (ok)
			return true;
	}
	return false;
}

/* If the processor has none, it's how long it takes to let other programs run, which varies a little. It'd be hard to
 * guess, but nobody's measured how hard: don't make keys that matter with it */
static u32 collect_random(void)
{
	static u64 state = 0x9E3779B97F4A7C15ULL;
	for (int i = 0; i < 64; i++) {
		yield();
		state = (state ^ read_counter()) * 0xBF58476D1CE4E5B9ULL;
		state ^= state >> 29;
	}
	return state >> 32;
}

int getentropy(void *to, size_t size)
{
	if (size > 256)
		return fail(EIO);
	for (size_t at = 0; at < size; at += sizeof(u32)) {
		u32 random;
		if (!read_random(&random))
			random = collect_random();
		memcpy((char *)to + at, &random, (size - at < sizeof(random)) ? size - at : sizeof(random));
	}
	return 0;
}

/* ---- Shared libraries (see dlfcn.h) ---- */

static bool dl_failed; /* (and dlerror hasn't said so yet) */

void *dlopen(const char *file, int mode)
{
	(void)file;
	(void)mode;
	dl_failed = true;
	return NULL;
}

void *dlsym(void *restrict library, const char *restrict name)
{
	(void)library;
	(void)name;
	dl_failed = true;
	return NULL;
}

int dlclose(void *library)
{
	(void)library;
	dl_failed = true;
	return -1;
}

char *dlerror(void)
{
	static char why[] = "BFOS can't load a library once a program has started";
	return __atomic_exchange_n(&dl_failed, false, __ATOMIC_RELAXED) ? why : NULL;
}

/* ---- How much there can be ---- */

int getpagesize(void)
{
	return PAGE;
}

long sysconf(int what)
{
	switch (what) {
	case _SC_PAGESIZE:
		return PAGE;
	case _SC_OPEN_MAX:
		return FILES_MAX;
	case _SC_CLK_TCK:
		return CLOCKS_PER_SEC;
	case _SC_NPROCESSORS_CONF:
	case _SC_NPROCESSORS_ONLN:
		return 1; /* (the kernels don't say) */
	}
	return fail(EINVAL);
}

long pathconf(const char *path, int what)
{
	(void)path;
	switch (what) {
	case _PC_NAME_MAX:
	case _PC_PATH_MAX:
		return FILE_PATH_MAX - 1;
	case _PC_LINK_MAX:
		return 1;
	case _PC_NO_TRUNC:
		return 1;
	}
	return fail(EINVAL);
}

long fpathconf(int fd, int what)
{
	(void)fd;
	return pathconf("", what);
}
