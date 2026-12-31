// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* Files (and what else has a file descriptor), for newlib. Nothing else knows that one is open: this remembers what it's
 * called, and where in it the program is up to. (So if it's deleted, it's gone) */

#define _GNU_SOURCE /* (dup3 and pipe2) */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <reent.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "extra/child_files.h"
#include "extra/children.h"
#include "extra/file_hooks.h"
#include "extra/program_io.h"
#include "extra/stream_hooks.h"

#include "files.h"

#define BLOCK 8192 /* (how much stdio reads at once) */

/* What a file descriptor is for. More than one can be for the same (dup), here or in what this program started */
struct open {
	enum { TERMINAL, REGULAR, STREAM, PIPE, NOWHERE, GIVEN } kind; /* (exec's program can have another libc: only add to these) */
	int refs;
	int flags; /* (open's) */
	int fd; /* (TERMINAL: 0, 1 or 2. GIVEN: what whoever started us knows it as) */
	char type; /* (GIVEN) FILE_TYPE_* */
	char *path; /* (REGULAR) where it really is. It changes if it's renamed, with lock and files_lock */
	bool gone; /* (REGULAR) it's been deleted: path is what it's called until it's closed */
	off_t at;
	pthread_mutex_t lock; /* (for at) */
	const stream_hooks *stream;
	void *cookie;
	struct pipe *pipe;
};

struct slot {
	struct open *open; /* (NULL: it isn't) */
	bool cloexec; /* it isn't for what this program starts */
};

struct child_files_s {
	struct slot files[FILES_MAX];
};

/* (refs is one more than there are, so they're never freed) */
static struct open terminals[3] = {
	{ .kind = TERMINAL, .refs = 2, .flags = O_RDWR, .fd = 0 },
	{ .kind = TERMINAL, .refs = 2, .flags = O_RDWR, .fd = 1 },
	{ .kind = TERMINAL, .refs = 2, .flags = O_RDWR, .fd = 2 },
};
static struct slot files[FILES_MAX] = { { &terminals[0], false }, { &terminals[1], false }, { &terminals[2], false } };
static pthread_mutex_t files_lock = PTHREAD_MUTEX_INITIALIZER; /* (for that, and everyone's refs) */
static const file_hooks *hooks = NULL;

void __libc_set_files(const file_hooks *h)
{
	hooks = h;
}

bool __libc_has_files(void)
{
	return hooks != NULL;
}

static int fail(int *error, int reason)
{
	*error = reason;
	return -1;
}

/* What a hook returned, as a system call does */
static int answer(int *error, int got)
{
	return got < 0 ? fail(error, -got) : got;
}

int __libc_real_path(const char *path, bool follow, char to[FILE_PATH_MAX], u64 *size)
{
	return (hooks != NULL) ? hooks->real(path, follow, to, size) : -ENOENT;
}

int __libc_read_link(const char *path, char *to, size_t max)
{
	return (hooks != NULL) ? hooks->read_link(path, to, max) : -ENOENT;
}

int __libc_make_link(const char *path, const char *to)
{
	return (hooks != NULL) ? hooks->write(path, 0, to, strlen(to), FILE_CREATE | FILE_NEW | FILE_LINK, NULL) : -ENOENT;
}

u32 __libc_who(void)
{
	return (hooks != NULL) ? hooks->who() : 0;
}

/* Change something about a file. what is FILE_TIME, or another that says what offset is */
static int set_about(const char *path, bool follow, u32 what, u64 offset)
{
	char full[FILE_PATH_MAX], real[FILE_PATH_MAX];
	int got = __libc_full_path(path, full);
	if (got == 0)
		got = __libc_real_path(full, follow, real, NULL);
	return got < 0 ? got : hooks->write(real, offset, "", 0, what, NULL);
}

int __libc_set_time(const char *path, bool follow, time_t when)
{
	return set_about(path, follow, FILE_TIME, when);
}

int __libc_set_mode(const char *path, u32 mode)
{
	return set_about(path, true, FILE_MODE, mode & 07777);
}

int __libc_set_owner(const char *path, bool follow, u32 owner)
{
	return set_about(path, follow, FILE_OWNER, owner);
}

/* ---- What's open ---- */

static struct open *use(struct open *o)
{
	if (o != NULL)
		__atomic_add_fetch(&o->refs, 1, __ATOMIC_RELAXED);
	return o;
}

static bool is_open(const char *path);

static int unuse(struct open *o)
{
	int got = 0;
	if (__atomic_sub_fetch(&o->refs, 1, __ATOMIC_ACQ_REL) > 0)
		return 0;
	if (o->kind == STREAM)
		got = o->stream->close(o->cookie);
	else if (o->kind == PIPE)
		pipe_close(o->pipe, o->flags & O_WRONLY);
	else if (o->kind == GIVEN)
		__program_close(o->fd);
	if (o->gone && !is_open(o->path))
		hooks->write(o->path, 0, "", 0, FILE_DELETE, NULL);
	free(o->path);
	free(o);
	return got;
}

/* The one that a file descriptor is for. unuse it (NULL: there isn't one) */
static struct open *find_in(const struct slot *slots, int fd)
{
	pthread_mutex_lock(&files_lock);
	struct open *o = (fd >= 0 && fd < FILES_MAX) ? use(slots[fd].open) : NULL;
	pthread_mutex_unlock(&files_lock);
	return o;
}

static struct open *find(int fd)
{
	return find_in(files, fd);
}

/* Give one the first file descriptor that's free, from this on. (-1: there isn't one. It's still the caller's then) */
static int add(struct open *o, int from, bool cloexec)
{
	pthread_mutex_lock(&files_lock);
	int fd = from;
	while (fd < FILES_MAX && files[fd].open != NULL)
		fd++;
	if (fd < FILES_MAX)
		files[fd] = (struct slot){ o, cloexec };
	pthread_mutex_unlock(&files_lock);
	return (fd < FILES_MAX) ? fd : -1;
}

/* Put one in a slot, instead of what's there (NULL: nothing). It's true if something was */
static bool put(struct slot *slot, struct open *o, bool cloexec, int *result)
{
	pthread_mutex_lock(&files_lock);
	struct open *old = slot->open;
	*slot = (struct slot){ o, cloexec };
	pthread_mutex_unlock(&files_lock);
	*result = (old != NULL) ? unuse(old) : 0;
	return old != NULL;
}

static struct open *new_open(int kind, int flags)
{
	struct open *o = calloc(1, sizeof(*o));
	if (o != NULL) {
		o->kind = kind;
		o->refs = 1;
		o->flags = flags;
		pthread_mutex_init(&o->lock, NULL);
	}
	return o;
}

int __libc_add_stream(const stream_hooks *h, void *cookie)
{
	struct open *o = new_open(STREAM, O_RDWR);
	if (o == NULL)
		return -1;
	o->stream = h;
	o->cookie = cookie;
	const int fd = add(o, 0, false);
	if (fd < 0)
		free(o); /* (it isn't closed) */
	return fd;
}

void *__libc_get_stream(int fd, const stream_hooks *h)
{
	struct open *o = find(fd);
	void *cookie = (o != NULL && o->kind == STREAM && o->stream == h) ? o->cookie : NULL;
	if (o != NULL)
		unuse(o);
	return cookie;
}

void __files_given(const char *types)
{
	for (int fd = 0; fd < FILES_MAX && *types != '\0'; fd++, types++) {
		int nothing;
		if (*types == FILE_TYPE_TERMINAL && fd < 3)
			continue; /* (it can still be __libc_set_stdio's) */
		struct open *o = NULL;
		if (*types == FILE_TYPE_TERMINAL) {
			o = use(&terminals[1]);
		} else if (*types != FILE_TYPE_NONE && (o = new_open(GIVEN, O_RDWR)) != NULL) {
			o->fd = fd;
			o->type = *types;
		}
		put(&files[fd], o, false, &nothing);
	}
}

bool file_path(int fd, char path[FILE_PATH_MAX])
{
	struct open *o = find(fd);
	const bool has = o != NULL && o->kind == REGULAR;
	if (has) {
		pthread_mutex_lock(&o->lock);
		strcpy(path, o->path);
		pthread_mutex_unlock(&o->lock);
	}
	if (o != NULL)
		unuse(o);
	return has;
}

/* ---- Paths ---- */

/* How big is it ? (-1: there isn't one, or it's too big for off_t) */
static off_t get_size(int *error, const char *path)
{
	char nothing;
	u64 size;
	int got = (hooks != NULL) ? hooks->read(path, 0, &nothing, 0, 0, &size) : -ENOENT;
	if (got < 0)
		return fail(error, -got);
	if (size > LONG_MAX)
		return fail(error, EOVERFLOW);
	return size;
}

/* Do something to a file without writing anything in it. (mode is for a new one) */
static int change(int *error, const char *path, u32 how, u32 mode)
{
	int got = (hooks != NULL) ? hooks->write(path, mode, "", 0, how, NULL) : -ENOENT;
	return got < 0 ? fail(error, -got) : 0;
}

/* Change a file's path to where it really is */
static int find_file(int *error, char path[FILE_PATH_MAX])
{
	char real[FILE_PATH_MAX];
	const int got = __libc_real_path(path, true, real, NULL);
	if (got != FILE_IS_FILE)
		return fail(error, got < 0 ? -got : EISDIR);
	strcpy(path, real);
	return 0;
}

/* Make it, empty it, or see that it's there, as flags says */
static int prepare(int *error, char path[FILE_PATH_MAX], int flags, int mode)
{
	const bool excl = (flags & O_CREAT) && (flags & O_EXCL);
	if ((flags & O_ACCMODE) == O_RDONLY && !(flags & O_TRUNC) && !excl) {
		if (find_file(error, path) == 0) {
			char first; /* (only trying says if we can) */
			const int got = hooks->read(path, 0, &first, 1, 0, NULL);
			return got == -EACCES ? fail(error, EACCES) : 0;
		}
		if (!(flags & O_CREAT) || *error != ENOENT)
			return -1;
	}
	if (change(error, path, ((flags & O_CREAT) ? FILE_CREATE : 0) | (excl ? FILE_NEW : 0)
			| ((flags & O_TRUNC) ? FILE_TRUNCATE : 0), __libc_new_mode(mode)) < 0)
		return -1;
	return find_file(error, path);
}

/* There are no files for devices, but everything from unix expects this one */
static bool is_nowhere(const char *path)
{
	return strcmp(path, "/dev/null") == 0;
}

static struct open *open_path(int *error, const char *name, int flags, int mode)
{
	char path[FILE_PATH_MAX];
	const int bad = __libc_full_path(name, path);
	if (bad != 0) {
		*error = -bad;
		return NULL;
	}
	const bool nowhere = is_nowhere(path);
	if (!nowhere && prepare(error, path, flags, mode) < 0)
		return NULL;
	struct open *o = new_open(nowhere ? NOWHERE : REGULAR, flags & (O_ACCMODE | O_APPEND));
	if (o != NULL && !nowhere && (o->path = strdup(path)) == NULL) {
		free(o);
		o = NULL;
	}
	if (o == NULL)
		*error = ENOMEM;
	return o;
}

int file_open(int *error, const char *name, int flags, int mode)
{
	struct open *o = open_path(error, name, flags, mode);
	if (o == NULL)
		return -1;
	const int fd = add(o, 0, flags & O_CLOEXEC);
	if (fd < 0) {
		unuse(o);
		return fail(error, EMFILE);
	}
	return fd;
}

/* Those that are open are where they really are, so to look for one of them this has to be too. (Not where it goes, if
 * it's a link: that's what's deleted or renamed) */
static void find_for_open(char path[FILE_PATH_MAX])
{
	char real[FILE_PATH_MAX];
	bool any = false;
	pthread_mutex_lock(&files_lock);
	for (int fd = 0; fd < FILES_MAX && !any; fd++)
		any = files[fd].open != NULL && files[fd].open->kind == REGULAR;
	pthread_mutex_unlock(&files_lock);
	if (any && __libc_real_path(path, false, real, NULL) >= 0)
		strcpy(path, real);
}

/* Does this program have it open ? */
static bool is_open(const char *path)
{
	bool found = false;
	pthread_mutex_lock(&files_lock);
	for (int fd = 0; fd < FILES_MAX && !found; fd++) {
		const struct open *o = files[fd].open;
		found = o != NULL && o->kind == REGULAR && strcmp(o->path, path) == 0;
	}
	pthread_mutex_unlock(&files_lock);
	return found;
}

/* What was called from is called to now, so whatever has it open (or something in it, for a directory) has to know */
static void follow(const char *from, const char *to, bool gone)
{
	const size_t length = strlen(from);
	pthread_mutex_lock(&files_lock);
	for (int fd = 0; fd < FILES_MAX; fd++) {
		struct open *o = files[fd].open;
		char path[FILE_PATH_MAX];
		if (o == NULL || o->kind != REGULAR || strncmp(o->path, from, length) != 0
			|| (o->path[length] != '\0' && o->path[length] != '/')
			|| snprintf(path, sizeof(path), "%s%s", to, o->path + length) >= (int)sizeof(path))
			continue;
		char *new = strdup(path);
		if (new == NULL)
			continue;
		pthread_mutex_lock(&o->lock);
		free(o->path);
		o->path = new;
		o->gone |= gone;
		pthread_mutex_unlock(&o->lock);
	}
	pthread_mutex_unlock(&files_lock);
}

/* Delete what's been hidden, and nobody closed */
static void delete_hidden(void)
{
	for (int fd = 0; fd < FILES_MAX; fd++) {
		struct open *o = find(fd);
		int nothing;
		if (o != NULL && o->gone)
			put(&files[fd], NULL, false, &nothing);
		if (o != NULL)
			unuse(o);
	}
}

static void delete_at_exit(void)
{
	static bool registered;
	if (!__atomic_exchange_n(&registered, true, __ATOMIC_RELAXED))
		atexit(delete_hidden);
}

/* A file that this program has open can be deleted, and it still has what's in it until it's closed. File systems only
 * know files by name, so it gets one that nobody looks for. (false: it isn't open, or it can't have one) */
static bool hide(const char *path)
{
	static u32 number;
	char hidden[FILE_PATH_MAX];
	const char *slash = strrchr(path, '/');
	if (hooks == NULL || slash == NULL || !is_open(path))
		return false;
	const int length = snprintf(hidden, sizeof(hidden), "%.*s/.deleted-%d-%u", (int)(slash - path), path, (int)getpid(),
		(unsigned)__atomic_add_fetch(&number, 1, __ATOMIC_RELAXED));
	if (length >= (int)sizeof(hidden) || hooks->write(path, 0, hidden, length + 1, FILE_RENAME, NULL) < 0)
		return false;
	follow(path, hidden, true);
	delete_at_exit();
	return true;
}

int file_unlink(int *error, const char *name)
{
	char path[FILE_PATH_MAX];
	const int bad = __libc_full_path(name, path);
	if (bad != 0)
		return fail(error, -bad);
	find_for_open(path);
	return hide(path) ? 0 : change(error, path, FILE_DELETE, 0);
}

/* (newlib's own one is only unlink, but it's for empty directories too) */
int _remove_r(struct _reent *r, const char *name)
{
	int error = 0;
	int got = file_unlink(&error, name);
	if (got < 0 && error == EISDIR) {
		char path[FILE_PATH_MAX];
		const int bad = __libc_full_path(name, path);
		got = bad != 0 ? fail(&error, -bad) : change(&error, path, FILE_DELETE | FILE_DIRECTORY, 0);
	}
	if (got < 0)
		r->_errno = error;
	return got;
}

int remove(const char *name)
{
	return _remove_r(_REENT, name);
}

/* (newlib's own one uses link and unlink) */
int _rename_r(struct _reent *r, const char *old, const char *new)
{
	char from[FILE_PATH_MAX], to[FILE_PATH_MAX];
	int got = __libc_full_path(old, from);
	if (got == 0)
		got = __libc_full_path(new, to);
	if (got == 0)
		find_for_open(from);
	if (got == 0)
		got = (hooks != NULL) ? hooks->write(from, 0, to, strlen(to) + 1, FILE_RENAME, NULL) : -ENOENT;
	if (got < 0) {
		r->_errno = -got;
		return -1;
	}
	find_for_open(to);
	follow(from, to, false);
	return 0;
}

/* Write it all. 0, or -errno */
static int write_whole(const char *path, const char *from, size_t count, u32 how)
{
	size_t done = 0;
	do {
		const int got = hooks->write(path, done, from + done, count - done, how, NULL);
		if (got < 0 || (got == 0 && count > done))
			return got < 0 ? got : -EIO;
		done += got;
		how &= FILE_OPEN;
	} while (done < count);
	return 0;
}

/* Make a file this long. File systems can only take out all of what's in one, so what's kept is written again. (If the
 * power goes at the wrong time, some of it could be lost) */
static int set_size(const char *path, off_t length, u32 open)
{
	int error = 0;
	const off_t size = get_size(&error, path);
	if (size < 0 || length < 0)
		return size < 0 ? -error : -EINVAL;
	if (length == size)
		return 0;
	if (length > size) { /* (what's between is 0 too) */
		const int got = hooks->write(path, length - 1, "", 1, open, NULL);
		return got < 0 ? got : 0;
	}
	char *kept = malloc(length + 1);
	int got = (kept != NULL) ? 0 : -ENOMEM;
	for (off_t at = 0; got >= 0 && at < length; at += got) {
		got = hooks->read(path, at, kept + at, length - at, open, NULL);
		if (got == 0)
			got = -EIO;
	}
	if (got >= 0)
		got = write_whole(path, kept, length, FILE_TRUNCATE | open);
	free(kept);
	return got;
}

int truncate(const char *name, off_t length)
{
	char path[FILE_PATH_MAX];
	int got = __libc_full_path(name, path);
	if (got == 0)
		got = set_size(path, length, 0);
	errno = got < 0 ? -got : errno;
	return got < 0 ? -1 : 0;
}

int ftruncate(int fd, off_t length)
{
	struct open *o = find(fd);
	int got = -EBADF;
	if (o != NULL) {
		if (o->kind != REGULAR || (o->flags & O_ACCMODE) == O_RDONLY) {
			got = -EINVAL; /* (whoever started us can't be asked to, if it's theirs) */
		} else {
			pthread_mutex_lock(&o->lock);
			got = set_size(o->path, length, FILE_OPEN);
			pthread_mutex_unlock(&o->lock);
		}
		unuse(o);
	}
	errno = got < 0 ? -got : errno;
	return got < 0 ? -1 : 0;
}

/* Nothing has a number, but programs look at this to see if two files are the same one */
static ino_t number_of(const char *path)
{
	u32 hash = 2166136261u; /* (FNV-1a) */
	for (; *path != '\0'; path++)
		hash = (hash ^ (u8)*path) * 16777619u;
	return hash != 0 ? hash : 1;
}

int rename(const char *old, const char *new)
{
	return _rename_r(_REENT, old, new);
}

static void describe(struct stat *pstat, mode_t mode, off_t size)
{
	memset(pstat, 0, sizeof(*pstat));
	pstat->st_mode = mode;
	pstat->st_nlink = 1;
	pstat->st_size = size;
	pstat->st_blksize = BLOCK;
	pstat->st_uid = getuid();
	pstat->st_gid = getgid();
}

/* (its whole path.) links: if it's a link, is it about where that goes ? */
static int stat_path(int *error, const char *path, bool links, struct stat *pstat)
{
	char real[FILE_PATH_MAX];
	u64 size;
	if (is_nowhere(path)) {
		describe(pstat, S_IFCHR | 0666, 0);
		return 0;
	}
	const int got = __libc_real_path(path, links, real, &size);
	if (got < 0)
		return fail(error, -got);
	if (size > LONG_MAX)
		return fail(error, EOVERFLOW);
	/* (if nothing says who can do what, it's ours, it can be read, and it could be a program. Writing it might not work) */
	describe(pstat, got == FILE_IS_DIRECTORY ? S_IFDIR | 0755 : got == FILE_IS_LINK ? S_IFLNK | 0777 : S_IFREG | 0755,
		got == FILE_IS_DIRECTORY ? 0 : size);
	pstat->st_ino = number_of(real);
	file_about about;
	if (!hooks->about(real, &about))
		return 0;
	pstat->st_mtime = pstat->st_ctime = pstat->st_atime = about.changed;
	if (about.owner != 0) {
		pstat->st_uid = pstat->st_gid = about.owner;
		pstat->st_mode = (pstat->st_mode & S_IFMT) | (about.mode & 07777);
	}
	return 0;
}

static int stat_name(int *error, const char *name, bool links, struct stat *pstat)
{
	char path[FILE_PATH_MAX];
	const size_t length = strlen(name);
	const bool slash = (length > 0 && name[length - 1] == '/'); /* (then it has to be a directory, or a link to one) */
	const int bad = __libc_full_path(name, path);
	if (bad != 0)
		return fail(error, -bad);
	if (stat_path(error, path, links || slash, pstat) != 0)
		return -1;
	return slash && !S_ISDIR(pstat->st_mode) ? fail(error, ENOTDIR) : 0;
}

int file_stat(int *error, const char *name, struct stat *pstat)
{
	return stat_name(error, name, true, pstat);
}

int lstat(const char *restrict name, struct stat *restrict pstat)
{
	return stat_name(&errno, name, false, pstat);
}

/* ---- Using one. These return -EBADF and so on ---- */

/* (the hooks do up to 8 KB each time, but programs expect all of what they ask a file for) */

static int read_file(struct open *o, void *to, size_t count)
{
	pthread_mutex_lock(&o->lock);
	if (count > (size_t)(LONG_MAX - o->at))
		count = LONG_MAX - o->at;
	if (count > INT_MAX)
		count = INT_MAX;
	size_t done = 0;
	u64 size = 0;
	int got;
	do {
		got = (hooks != NULL) ? hooks->read(o->path, o->at, (char *)to + done, count - done, FILE_OPEN, &size) : -EIO;
		if (got > 0) {
			o->at += got;
			done += got;
		}
	} while (got > 0 && done < count && (u64)o->at < size);
	pthread_mutex_unlock(&o->lock);
	return done > 0 ? (int)done : got;
}

static int write_file(struct open *o, const void *from, size_t count)
{
	const u32 how = FILE_OPEN | ((o->flags & O_APPEND) ? FILE_APPEND : 0);
	u64 size = 0;
	size_t done = 0;
	int got = -EFBIG;
	pthread_mutex_lock(&o->lock);
	if (count <= (size_t)(LONG_MAX - o->at)) {
		do {
			got = (hooks != NULL) ? hooks->write(o->path, o->at, (const char *)from + done, count - done, how, &size) : -EIO;
			if (got >= 0)
				o->at = (how & FILE_APPEND) ? (off_t)size : o->at + got;
			if (got > 0)
				done += got;
		} while (got > 0 && done < count);
	}
	pthread_mutex_unlock(&o->lock);
	return done > 0 ? (int)done : got;
}

/* (one that this was started with. Only files are sure to have more) */
static int read_given(struct open *o, void *to, size_t max, bool wait)
{
	size_t done = 0;
	int got;
	if (max > INT_MAX)
		max = INT_MAX;
	do {
		got = __program_read(o->fd, (char *)to + done, max - done, wait);
		if (got > 0)
			done += got;
	} while (got > 0 && done < max && o->type == FILE_TYPE_FILE);
	return done > 0 ? (int)done : got;
}

/* (wait is for pipes: see files.h) */
static int read_open(struct open *o, void *to, size_t max, bool wait)
{
	if ((o->flags & O_ACCMODE) == O_WRONLY)
		return -EBADF;
	switch (o->kind) {
		case TERMINAL:
			return terminal_read(to, max);
		case REGULAR:
			return read_file(o, to, max);
		case STREAM:
			return o->stream->read(o->cookie, to, max);
		case PIPE:
			return pipe_read(o->pipe, to, max, wait);
		case NOWHERE:
			return 0;
		default:
			return read_given(o, to, max, wait);
	}
}

static int write_open(struct open *o, const void *from, size_t count, bool wait)
{
	if ((o->flags & O_ACCMODE) == O_RDONLY)
		return -EBADF;
	if (count == 0)
		return 0;
	if (count > INT_MAX)
		count = INT_MAX;
	switch (o->kind) {
		case TERMINAL:
			return terminal_write(o->fd, from, count);
		case REGULAR:
			return write_file(o, from, count);
		case STREAM:
			return o->stream->write(o->cookie, from, count);
		case PIPE:
			return pipe_write(o->pipe, from, count, wait);
		case NOWHERE:
			return count;
		default:
			return __program_write(o->fd, from, count, wait);
	}
}

static s64 seek_open(struct open *o, s64 pos, int whence)
{
	if (o->kind == GIVEN)
		return __program_seek(o->fd, pos, whence);
	if (o->kind == NOWHERE)
		return 0;
	if (o->kind != REGULAR)
		return -ESPIPE;
	int error = 0;
	s64 from = 0;
	pthread_mutex_lock(&o->lock);
	if (whence == SEEK_CUR)
		from = o->at;
	else if (whence == SEEK_END)
		from = get_size(&error, o->path);
	else if (whence != SEEK_SET)
		error = EINVAL;
	s64 result = -error;
	if (error == 0) {
		if (pos < -from)
			result = -EINVAL;
		else if (pos > LONG_MAX - from)
			result = -EOVERFLOW;
		else
			result = o->at = from + pos;
	}
	pthread_mutex_unlock(&o->lock);
	return result;
}

/* ---- System calls ---- */

int file_close(int *error, int fd)
{
	int got;
	if (fd < 0 || fd >= FILES_MAX || !put(&files[fd], NULL, false, &got))
		return fail(error, EBADF);
	return answer(error, got);
}

/* (for this program itself, and not one that it started) */
static bool waits(const struct open *o)
{
	return o->kind == STREAM || !(o->flags & O_NONBLOCK);
}

ssize_t file_read(int *error, int fd, void *buf, size_t count)
{
	struct open *o = find(fd);
	if (o == NULL)
		return fail(error, EBADF);
	const int got = read_open(o, buf, count, waits(o));
	unuse(o);
	return answer(error, got == -PROGRAM_LATER ? -EAGAIN : got);
}

ssize_t file_write(int *error, int fd, const void *buf, size_t count)
{
	struct open *o = find(fd);
	if (o == NULL)
		return fail(error, EBADF);
	const int got = write_open(o, buf, count, waits(o));
	unuse(o);
	if (got == -EPIPE)
		raise(SIGPIPE);
	return answer(error, got == -PROGRAM_LATER ? -EAGAIN : got);
}

off_t file_lseek(int *error, int fd, off_t pos, int whence)
{
	struct open *o = find(fd);
	if (o == NULL)
		return fail(error, EBADF);
	const s64 at = seek_open(o, pos, whence);
	unuse(o);
	if (at > LONG_MAX)
		return fail(error, EOVERFLOW);
	return at < 0 ? fail(error, -at) : (off_t)at;
}

static char type_of(const struct open *o)
{
	switch (o->kind) {
		case TERMINAL:
			return FILE_TYPE_TERMINAL;
		case REGULAR:
			return FILE_TYPE_FILE;
		case STREAM:
			return FILE_TYPE_SOCKET;
		case PIPE:
		case NOWHERE: /* (what this starts can only ask us to read or write it) */
			return FILE_TYPE_PIPE;
		default:
			return o->type;
	}
}

int file_fstat(int *error, int fd, struct stat *pstat)
{
	struct open *o = find(fd);
	int result = 0;
	if (o == NULL)
		return fail(error, EBADF);
	if (o->kind == REGULAR) {
		pthread_mutex_lock(&o->lock);
		result = stat_path(error, o->path, true, pstat);
		pthread_mutex_unlock(&o->lock);
	} else if (o->kind == GIVEN && o->type == FILE_TYPE_FILE) {
		/* (all that they can say is where it is) */
		const s64 at = __program_seek(o->fd, 0, SEEK_CUR), end = __program_seek(o->fd, 0, SEEK_END);
		if (at >= 0)
			__program_seek(o->fd, at, SEEK_SET);
		describe(pstat, S_IFREG | S_IRUSR | S_IWUSR, end >= 0 ? end : 0);
	} else {
		const char type = type_of(o);
		describe(pstat, (type == FILE_TYPE_TERMINAL || o->kind == NOWHERE) ? S_IFCHR : type == FILE_TYPE_PIPE ? S_IFIFO : S_IFSOCK, 0);
	}
	unuse(o);
	return result;
}

/* (stdout is written a line at a time if it is) */
int file_isatty(int *error, int fd)
{
	struct open *o = find(fd);
	const bool is = o != NULL && type_of(o) == FILE_TYPE_TERMINAL;
	if (!is)
		*error = (o != NULL) ? ENOTTY : EBADF;
	if (o != NULL)
		unuse(o);
	return is;
}

static int set_flags(struct open *o, int flags)
{
	int got = 0;
	if (o->kind == STREAM) {
		got = o->stream->set_flags(o->cookie, flags);
		if (got >= 0)
			o->flags = O_RDWR | (flags & O_NONBLOCK);
	} else if (o->kind == REGULAR) {
		o->flags = (o->flags & O_ACCMODE) | (flags & O_APPEND);
	} else if (type_of(o) == FILE_TYPE_PIPE) {
		o->flags = (o->flags & O_ACCMODE) | (flags & O_NONBLOCK);
	} else if (flags & O_NONBLOCK) {
		got = -EINVAL; /* (nothing else has it yet) */
	}
	return got;
}

int file_fcntl(int *error, int fd, int what, int arg)
{
	struct open *o = find(fd);
	int got = -EINVAL;
	if (o == NULL)
		return fail(error, EBADF);
	if (what == F_GETFL) {
		got = o->flags;
	} else if (what == F_SETFL) {
		got = set_flags(o, arg);
	} else if (what == F_GETFD) {
		got = files[fd].cloexec ? FD_CLOEXEC : 0;
	} else if (what == F_SETFD) {
		files[fd].cloexec = arg & FD_CLOEXEC;
		got = 0;
	} else if ((what == F_DUPFD || what == F_DUPFD_CLOEXEC) && arg >= 0 && arg < FILES_MAX) {
		got = add(use(o), arg, what == F_DUPFD_CLOEXEC);
		if (got < 0) {
			unuse(o);
			got = -EMFILE;
		}
	}
	unuse(o);
	return answer(error, got);
}

int dup(int fd)
{
	return fcntl(fd, F_DUPFD, 0);
}

static int dup_to(int from, int to, bool cloexec)
{
	int nothing;
	struct open *o = find(from);
	if (o == NULL || to < 0 || to >= FILES_MAX) {
		if (o != NULL)
			unuse(o);
		errno = EBADF;
		return -1;
	}
	put(&files[to], o, cloexec, &nothing);
	return to;
}

int dup2(int from, int to)
{
	return (from == to) ? (fcntl(from, F_GETFD) < 0 ? -1 : to) : dup_to(from, to, false);
}

int dup3(int from, int to, int flags)
{
	if (from == to) {
		errno = EINVAL;
		return -1;
	}
	return dup_to(from, to, flags & O_CLOEXEC);
}

int pipe2(int fds[2], int flags)
{
	struct pipe *p = pipe_new();
	struct open *ends[2] = { new_open(PIPE, O_RDONLY | (flags & O_NONBLOCK)), new_open(PIPE, O_WRONLY | (flags & O_NONBLOCK)) };
	if (p == NULL || ends[0] == NULL || ends[1] == NULL) {
		if (p != NULL) {
			pipe_close(p, false);
			pipe_close(p, true);
		}
		free(ends[0]);
		free(ends[1]);
		errno = ENOMEM;
		return -1;
	}
	ends[0]->pipe = ends[1]->pipe = p;
	int got[2];
	for (int i = 0; i < 2; i++)
		got[i] = add(ends[i], 0, flags & O_CLOEXEC);
	if (got[0] >= 0 && got[1] >= 0) {
		fds[0] = got[0];
		fds[1] = got[1];
		return 0;
	}
	for (int i = 0; i < 2; i++) {
		if (got[i] >= 0)
			close(got[i]);
		else
			unuse(ends[i]);
	}
	errno = EMFILE;
	return -1;
}

int pipe(int fds[2])
{
	return pipe2(fds, 0);
}

int __libc_pipe_events(int fd)
{
	struct open *o = find(fd);
	if (o == NULL)
		return -1;
	const int events = (o->kind == PIPE) ? pipe_events(o->pipe, (o->flags & O_ACCMODE) == O_WRONLY) : -1;
	unuse(o);
	return events;
}

/* ---- What's for a program that this one starts ---- */

child_files *__child_files_new(void)
{
	return calloc(1, sizeof(child_files));
}

child_files *__child_files_copy(void)
{
	child_files *c = __child_files_new();
	if (c == NULL)
		return NULL;
	pthread_mutex_lock(&files_lock);
	for (int i = 0; i < FILES_MAX; i++)
		c->files[i] = (struct slot){ use(files[i].open), files[i].cloexec };
	pthread_mutex_unlock(&files_lock);
	return c;
}

int __child_files_open(child_files *c, int fd, const char *path, int flags)
{
	int error, nothing;
	if (fd < 0 || fd >= FILES_MAX)
		return -EBADF;
	struct open *o = open_path(&error, path, flags, 0666);
	if (o == NULL)
		return -error;
	put(&c->files[fd], o, flags & O_CLOEXEC, &nothing);
	return 0;
}

int __child_files_dup2(child_files *c, int from, int to)
{
	int nothing;
	struct open *o = find_in(c->files, from);
	if (o == NULL || to < 0 || to >= FILES_MAX) {
		if (o != NULL)
			unuse(o);
		return -EBADF;
	}
	put(&c->files[to], o, false, &nothing); /* (from == to: it only changes that) */
	return 0;
}

int __child_files_close(child_files *c, int fd)
{
	int nothing;
	return (fd >= 0 && fd < FILES_MAX && put(&c->files[fd], NULL, false, &nothing)) ? 0 : -EBADF;
}

void __child_files_ready(child_files *c, char types[FILES_MAX + 1])
{
	for (int i = 0; i < FILES_MAX; i++) {
		if (c->files[i].cloexec)
			__child_files_close(c, i);
		types[i] = (c->files[i].open != NULL) ? type_of(c->files[i].open) : FILE_TYPE_NONE;
	}
	types[FILES_MAX] = '\0';
}

int __child_files_read(child_files *c, int fd, void *to, size_t max)
{
	struct open *o = find_in(c->files, fd);
	if (o == NULL)
		return -EBADF;
	const int got = read_open(o, to, max, false);
	unuse(o);
	return got;
}

int __child_files_write(child_files *c, int fd, const void *from, size_t count)
{
	struct open *o = find_in(c->files, fd);
	if (o == NULL)
		return -EBADF;
	const int got = write_open(o, from, count, false);
	unuse(o);
	return got;
}

s64 __child_files_seek(child_files *c, int fd, s64 pos, int whence)
{
	struct open *o = find_in(c->files, fd);
	if (o == NULL)
		return -EBADF;
	const s64 at = seek_open(o, pos, whence);
	unuse(o);
	return at;
}

void __child_files_use(child_files *c)
{
	int nothing;
	for (int i = 0; i < FILES_MAX; i++) {
		const struct slot s = (c != NULL) ? c->files[i] : (struct slot){ NULL, false };
		put(&files[i], s.open, s.cloexec, &nothing);
	}
	free(c);
}

void __child_files_free(child_files *c)
{
	for (int i = 0; i < FILES_MAX; i++)
		__child_files_close(c, i);
	free(c);
}

/* ---- What another process gets, when it takes this one's place ---- */

/* One of what's open, here (table 0) or in what this program started (from 1). false: there are no more */
struct place {
	int table, fd;
	const struct slot *slots;
};

#define EACH_PLACE(P) struct place P = { 0, -1, files }; next_place(&P);

static bool next_place(struct place *p)
{
	child_files *c;
	while (1) {
		if (p->slots != NULL && ++p->fd < FILES_MAX) {
			if (p->slots[p->fd].open != NULL && !p->slots[p->fd].cloexec)
				return true;
			continue;
		}
		if (!__children_files(p->table, &c))
			return false;
		p->table++;
		p->slots = (c != NULL) ? c->files : NULL;
		p->fd = -1;
	}
}

static struct open *open_at(const struct place *p)
{
	return p->slots[p->fd].open;
}

bool __files_can_move(void)
{
	if (!__children_hold())
		return false;
	bool can = true;
	for (EACH_PLACE(p))
		can &= open_at(&p)->kind != STREAM;
	__children_release();
	return can;
}

static bool is_kept(const struct open *o)
{
	for (EACH_PLACE(p)) {
		if (open_at(&p) == o)
			return true;
	}
	return false;
}

/* Which file descriptors of one table are for it ? */
static u64 fds_for(const struct slot *slots, const struct open *o)
{
	u64 fds = 0;
	for (int fd = 0; fd < FILES_MAX; fd++) {
		if (slots[fd].open == o && !slots[fd].cloexec)
			fds |= (u64)1 << fd;
	}
	return fds;
}

/* Is this the first place that has it ? Or, for a pipe, that has either end */
static bool is_first(const struct place *at, bool pipe)
{
	const struct open *o = open_at(at);
	for (EACH_PLACE(p)) {
		if (p.table == at->table && p.fd == at->fd)
			return true;
		if (open_at(&p) == o || (pipe && open_at(&p)->kind == PIPE && open_at(&p)->pipe == o->pipe))
			return false;
	}
	return true;
}

static u64 pipe_id(const struct pipe *p)
{
	return (pointer)p;
}

static int move_pipe(struct pipe *p, program_give give)
{
	union {
		program_pipe p;
		char space[sizeof(program_pipe) + PROGRAM_IO_MAX];
	} m = { .p = { .type = PROGRAM_PIPE, .pipe = pipe_id(p) } };
	for (EACH_PLACE(at)) {
		const struct open *o = open_at(&at);
		if (o->kind == PIPE && o->pipe == p)
			m.p.open[(o->flags & O_ACCMODE) == O_WRONLY] = true;
	}
	size_t done = 0;
	int got;
	do {
		m.p.length = m.p.open[0] ? pipe_look(p, done, m.p.data, PROGRAM_IO_MAX) : 0; /* (or nobody can read it) */
		m.p.data_length = sizeof(m.p) - 2 * sizeof(u32) + m.p.length;
		got = give(&m, sizeof(m.p) + m.p.length, NULL);
		done += m.p.length;
	} while (got == 0 && m.p.length > 0);
	return got;
}

static int move_file(struct open *o, program_give give)
{
	union {
		program_file f;
		char space[sizeof(program_file) + FILE_PATH_MAX];
	} m = { .f = { .type = PROGRAM_FILE, .fds = fds_for(files, o), .kind = o->kind, .flags = o->flags, .number = o->fd, .given = o->type } };
	pthread_mutex_lock(&o->lock);
	const char *path = (o->path != NULL) ? o->path : "";
	const size_t length = strlen(path) + 1; /* (it's never more than FILE_PATH_MAX) */
	m.f.at = (o->kind == PIPE) ? (s64)pipe_id(o->pipe) : o->at;
	m.f.gone = o->gone;
	memcpy(m.space + offsetof(program_file, path), path, length);
	pthread_mutex_unlock(&o->lock);
	const size_t size = offsetof(program_file, path) + length;
	m.f.data_length = size - 2 * sizeof(u32);
	return give(&m.f, size, NULL);
}

static int share_file(const struct open *o, program_give give)
{
	child_files *c;
	int got = 0;
	for (int child = 0; got == 0 && __children_files(child, &c); child++) {
		program_share s = { .type = PROGRAM_SHARE, .data_length = sizeof(s) - 2 * sizeof(u32), .child = child };
		s.fds = (c != NULL) ? fds_for(c->files, o) : 0;
		if (s.fds != 0)
			got = give(&s, sizeof(s), NULL);
	}
	return got;
}

/* (what this program started is held, and its other threads are about to end) */
int __files_move(program_give give)
{
	int got = 0;
	for (EACH_PLACE(p)) {
		struct open *o = open_at(&p);
		if (!is_first(&p, false))
			continue;
		if (o->kind == PIPE && is_first(&p, true))
			got = move_pipe(o->pipe, give);
		if (got == 0)
			got = move_file(o, give);
		if (got == 0)
			got = share_file(o, give);
		if (got != 0)
			break;
	}
	return got;
}

/* (this process is about to end, so nothing else has to be closed) */
void __files_leave(void (*close_given)(int fd))
{
	for (int fd = 0; fd < FILES_MAX; fd++) {
		const struct open *o = files[fd].open;
		if (o == NULL || is_kept(o))
			continue;
		bool kept = false; /* (it can have been opened twice) */
		if (o->gone) {
			for (EACH_PLACE(p))
				kept |= open_at(&p)->gone && strcmp(open_at(&p)->path, o->path) == 0;
		}
		if (o->kind == GIVEN)
			close_given(o->fd);
		else if (o->gone && !kept)
			hooks->write(o->path, 0, "", 0, FILE_DELETE, NULL);
	}
}

/* ---- and in the new one ---- */

static struct open *last_taken;

int __files_pipe_taken(const program_pipe *p, size_t size)
{
	if (size < sizeof(*p) || p->length != size - sizeof(*p))
		return -EINVAL;
	struct pipe *pipe = pipe_taken(p->pipe, p->open[0], p->open[1]);
	if (pipe == NULL)
		return -ENOMEM;
	return (pipe_write(pipe, p->data, p->length, false) == p->length) ? 0 : -EIO;
}

/* (0, or -ENOMEM) */
int __files_taken(const program_file *f, size_t size)
{
	struct open *o;
	int nothing;
	if (size <= offsetof(program_file, path) || ((const char *)f)[size - 1] != '\0')
		return -EINVAL;
	if (f->kind == TERMINAL) {
		o = use(&terminals[(f->number >= 0 && f->number < 3) ? f->number : 1]);
	} else {
		struct pipe *pipe = (f->kind == PIPE) ? pipe_find(f->at) : NULL;
		if (f->kind == PIPE && pipe == NULL)
			return -EINVAL;
		o = new_open(f->kind, f->flags);
		if (o == NULL)
			return -ENOMEM;
		o->fd = f->number;
		o->type = f->given;
		o->at = (f->kind == PIPE) ? 0 : f->at;
		o->pipe = pipe;
		o->gone = f->gone;
		if (f->kind == REGULAR && (o->path = strdup(f->path)) == NULL) {
			free(o);
			return -ENOMEM;
		}
		if (o->gone)
			delete_at_exit();
	}
	for (int fd = 0; fd < FILES_MAX; fd++) {
		if (f->fds & ((u64)1 << fd))
			put(&files[fd], use(o), false, &nothing);
	}
	__files_all_taken();
	last_taken = o; /* (it can be for what the other one started too, or only for that) */
	return 0;
}

void __files_shared(child_files *c, u64 fds)
{
	int nothing;
	for (int fd = 0; fd < FILES_MAX && last_taken != NULL; fd++) {
		if (fds & ((u64)1 << fd))
			put(&c->files[fd], use(last_taken), false, &nothing);
	}
}

void __files_all_taken(void)
{
	if (last_taken != NULL)
		unuse(last_taken);
	last_taken = NULL;
}
