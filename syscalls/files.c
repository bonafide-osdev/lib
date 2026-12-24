/* Files (and what else has a file descriptor), for newlib. Nothing else knows that one is open: this remembers what it's
 * called, and where in it the program is up to. (So if it's deleted, it's gone) */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "extra/file_hooks.h"
#include "extra/stream_hooks.h"

#include "files.h"

#define FIRST 3 /* (after stdin, stdout and stderr) */
#define MAX_FILES 64
#define BLOCK 8192 /* (how much stdio reads at once) */

struct file {
	char *path; /* (NULL: it isn't a file that's open) */
	off_t at;
	int flags; /* (open's) */
	const stream_hooks *stream; /* (NULL: it isn't something else) */
	void *cookie;
};

static struct file files[MAX_FILES];
static const file_hooks *hooks = NULL;

void __libc_set_files(const file_hooks *h)
{
	hooks = h;
}

static int fail(int *error, int reason)
{
	*error = reason;
	return -1;
}

static struct file *find(int fd)
{
	if (fd < FIRST || fd >= FIRST + MAX_FILES || files[fd - FIRST].path == NULL)
		return NULL;
	return &files[fd - FIRST];
}

static struct file *find_stream(int fd)
{
	if (fd < FIRST || fd >= FIRST + MAX_FILES || files[fd - FIRST].stream == NULL)
		return NULL;
	return &files[fd - FIRST];
}

bool file_is_open(int fd)
{
	return find(fd) != NULL || find_stream(fd) != NULL;
}

static int find_unused(void)
{
	int i = 0;
	while (i < MAX_FILES && file_is_open(FIRST + i))
		i++;
	return i;
}

int __libc_add_stream(const stream_hooks *h, void *cookie)
{
	const int i = find_unused();
	if (i == MAX_FILES)
		return -1;
	files[i] = (struct file){ .stream = h, .cookie = cookie, .flags = O_RDWR };
	return FIRST + i;
}

void *__libc_get_stream(int fd, const stream_hooks *h)
{
	const struct file *f = find_stream(fd);
	return (f != NULL && f->stream == h) ? f->cookie : NULL;
}

/* What one of those returned, as a system call does */
static int answer(int *error, int got)
{
	return got < 0 ? fail(error, -got) : got;
}

/* How big is it ? (-1: there isn't one, or it's too big for off_t) */
static off_t get_size(int *error, const char *path)
{
	char nothing;
	u64 size;
	int got = (hooks != NULL) ? hooks->read(path, 0, &nothing, 0, &size) : -ENOENT;
	if (got < 0)
		return fail(error, -got);
	if (size > LONG_MAX)
		return fail(error, EOVERFLOW);
	return size;
}

/* Do something to a file without writing anything in it */
static int change(int *error, const char *path, u32 how)
{
	int got = (hooks != NULL) ? hooks->write(path, 0, "", 0, how, NULL) : -ENOENT;
	return got < 0 ? fail(error, -got) : 0;
}

/* Make it, empty it, or see that it's there, as flags says */
static int prepare(int *error, const char *name, int flags)
{
	const bool excl = (flags & O_CREAT) && (flags & O_EXCL);
	if ((flags & O_ACCMODE) == O_RDONLY && !(flags & O_TRUNC) && !excl) {
		if (get_size(error, name) >= 0)
			return 0;
		if (!(flags & O_CREAT) || *error != ENOENT)
			return -1;
	}
	return change(error, name, ((flags & O_CREAT) ? FILE_CREATE : 0) | (excl ? FILE_NEW : 0)
		| ((flags & O_TRUNC) ? FILE_TRUNCATE : 0));
}

int file_open(int *error, const char *name, int flags)
{
	const int i = find_unused();
	if (i == MAX_FILES)
		return fail(error, EMFILE);
	if (prepare(error, name, flags) < 0)
		return -1;
	files[i].path = strdup(name);
	files[i].at = 0;
	files[i].flags = flags;
	return files[i].path != NULL ? FIRST + i : fail(error, ENOMEM);
}

int file_unlink(int *error, const char *name)
{
	return change(error, name, FILE_DELETE);
}

int file_fcntl(int *error, int fd, int what, int arg)
{
	struct file *s = find_stream(fd);
	if (s != NULL && what == F_SETFL) {
		const int got = s->stream->set_flags(s->cookie, arg);
		if (got >= 0)
			s->flags = O_RDWR | (arg & O_NONBLOCK);
		return answer(error, got);
	}
	if (s != NULL && what == F_GETFL)
		return s->flags;
	if (s != NULL)
		return (what == F_GETFD || what == F_SETFD) ? 0 : fail(error, EINVAL);
	const struct file *f = find(fd);
	if (f == NULL)
		return fail(error, EBADF);
	if (what == F_GETFL)
		return f->flags & (O_ACCMODE | O_APPEND);
	return (what == F_GETFD || what == F_SETFD) ? 0 : fail(error, EINVAL);
}

int file_close(int *error, int fd)
{
	struct file *s = find_stream(fd);
	if (s != NULL) {
		const stream_hooks *h = s->stream;
		s->stream = NULL;
		return answer(error, h->close(s->cookie));
	}
	struct file *f = find(fd);
	if (f == NULL)
		return fail(error, EBADF);
	free(f->path);
	f->path = NULL;
	return 0;
}

ssize_t file_read(int *error, int fd, void *buf, size_t count)
{
	const struct file *s = find_stream(fd);
	if (s != NULL)
		return answer(error, s->stream->read(s->cookie, buf, count));
	struct file *f = find(fd);
	if (f == NULL || (f->flags & O_ACCMODE) == O_WRONLY)
		return fail(error, EBADF);
	if (count > (size_t)(LONG_MAX - f->at))
		count = LONG_MAX - f->at;
	int got = (hooks != NULL) ? hooks->read(f->path, f->at, buf, count, NULL) : -EIO;
	if (got < 0)
		return fail(error, -got);
	f->at += got;
	return got;
}

ssize_t file_write(int *error, int fd, const void *buf, size_t count)
{
	const struct file *s = find_stream(fd);
	if (s != NULL)
		return answer(error, s->stream->write(s->cookie, buf, count));
	struct file *f = find(fd);
	const u32 how = (f != NULL && (f->flags & O_APPEND)) ? FILE_APPEND : 0;
	u64 size;
	if (f == NULL || (f->flags & O_ACCMODE) == O_RDONLY)
		return fail(error, EBADF);
	if (count == 0)
		return 0;
	if (count > (size_t)(LONG_MAX - f->at))
		return fail(error, EFBIG);
	int got = (hooks != NULL) ? hooks->write(f->path, f->at, buf, count, how, &size) : -EIO;
	if (got < 0)
		return fail(error, -got);
	f->at = (how & FILE_APPEND) ? (off_t)size : f->at + got;
	return got;
}

off_t file_lseek(int *error, int fd, off_t pos, int whence)
{
	struct file *f = find(fd);
	off_t from;
	if (f == NULL)
		return fail(error, find_stream(fd) != NULL ? ESPIPE : EBADF);
	if (whence == SEEK_SET)
		from = 0;
	else if (whence == SEEK_CUR)
		from = f->at;
	else if (whence == SEEK_END)
		from = get_size(error, f->path);
	else
		return fail(error, EINVAL);
	if (from < 0)
		return -1;
	if (pos < -from)
		return fail(error, EINVAL);
	if (pos > LONG_MAX - from)
		return fail(error, EOVERFLOW);
	f->at = from + pos;
	return f->at;
}

int file_stat(int *error, const char *path, struct stat *pstat)
{
	int why = 0;
	const off_t size = get_size(&why, path);
	const bool directory = (size < 0 && why == EISDIR);
	if (size < 0 && !directory)
		return fail(error, why);
	memset(pstat, 0, sizeof(*pstat));
	pstat->st_mode = (directory ? S_IFDIR : S_IFREG) | S_IRUSR | S_IRGRP | S_IROTH;
	pstat->st_nlink = 1;
	pstat->st_size = directory ? 0 : size;
	pstat->st_blksize = BLOCK;
	return 0;
}

int file_fstat(int *error, int fd, struct stat *pstat)
{
	const struct file *f = find(fd);
	if (find_stream(fd) != NULL) {
		memset(pstat, 0, sizeof(*pstat));
		pstat->st_mode = S_IFSOCK;
		return 0;
	}
	return f != NULL ? file_stat(error, f->path, pstat) : fail(error, EBADF);
}
