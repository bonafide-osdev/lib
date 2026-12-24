/* Files, for newlib. Nothing else knows that one is open: this remembers what it's
 * called, and where in it the program is up to. They can only be read so far */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "extra/file_hooks.h"

#include "files.h"

#define FIRST 3 /* (after stdin, stdout and stderr) */
#define MAX_FILES 64
#define BLOCK 8192 /* (how much stdio reads at once) */

struct file {
	char *path; /* (NULL: it isn't open) */
	off_t at;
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

bool file_is_open(int fd)
{
	return find(fd) != NULL;
}

/* How big is it ? (-1: there isn't one, or it's too big for off_t) */
static off_t get_size(int *error, const char *path)
{
	char nothing;
	u64 size;
	if (hooks == NULL || hooks->read(path, 0, &nothing, 0, &size) < 0)
		return fail(error, ENOENT);
	if (size > LONG_MAX)
		return fail(error, EOVERFLOW);
	return size;
}

int file_open(int *error, const char *name, int flags)
{
	if (get_size(error, name) < 0)
		return -1;
	if ((flags & O_ACCMODE) != O_RDONLY || (flags & O_TRUNC))
		return fail(error, EROFS);
	if ((flags & O_CREAT) && (flags & O_EXCL))
		return fail(error, EEXIST);
	for (int i = 0; i < MAX_FILES; i++) {
		if (files[i].path == NULL) {
			files[i].path = strdup(name);
			files[i].at = 0;
			return files[i].path != NULL ? FIRST + i : fail(error, ENOMEM);
		}
	}
	return fail(error, EMFILE);
}

int file_close(int *error, int fd)
{
	struct file *f = find(fd);
	if (f == NULL)
		return fail(error, EBADF);
	free(f->path);
	f->path = NULL;
	return 0;
}

ssize_t file_read(int *error, int fd, void *buf, size_t count)
{
	struct file *f = find(fd);
	if (f == NULL)
		return fail(error, EBADF);
	if (count > (size_t)(LONG_MAX - f->at))
		count = LONG_MAX - f->at;
	int got = (hooks != NULL) ? hooks->read(f->path, f->at, buf, count, NULL) : -1;
	if (got < 0)
		return fail(error, EIO);
	f->at += got;
	return got;
}

off_t file_lseek(int *error, int fd, off_t pos, int whence)
{
	struct file *f = find(fd);
	off_t from;
	if (f == NULL)
		return fail(error, EBADF);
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
	const off_t size = get_size(error, path);
	if (size < 0)
		return -1;
	memset(pstat, 0, sizeof(*pstat));
	pstat->st_mode = S_IFREG | S_IRUSR | S_IRGRP | S_IROTH;
	pstat->st_nlink = 1;
	pstat->st_size = size;
	pstat->st_blksize = BLOCK;
	return 0;
}

int file_fstat(int *error, int fd, struct stat *pstat)
{
	const struct file *f = find(fd);
	return f != NULL ? file_stat(error, f->path, pstat) : fail(error, EBADF);
}
