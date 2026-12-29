// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* Symbolic links. VFS follows them, so this is only for what's about the links themselves (and files.c has lstat) */

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "extra/file_hooks.h"

static int result(int got)
{
	if (got < 0) {
		errno = -got;
		return -1;
	}
	return got;
}

/* (what it goes to doesn't have to be there, or make sense) */
int symlink(const char *to, const char *name)
{
	char path[FILE_PATH_MAX];
	if (to[0] == '\0')
		return result(-ENOENT);
	if (strlen(to) >= FILE_PATH_MAX)
		return result(-ENAMETOOLONG);
	const int bad = __libc_full_path(name, path);
	const int got = (bad != 0) ? bad : __libc_make_link(path, to);
	return result(got > 0 ? 0 : got);
}

ssize_t readlink(const char *restrict name, char *restrict to, size_t size)
{
	char path[FILE_PATH_MAX];
	const int bad = __libc_full_path(name, path);
	return result(bad != 0 ? bad : __libc_read_link(path, to, size));
}

char *realpath(const char *restrict name, char *restrict to)
{
	char path[FILE_PATH_MAX], real[FILE_PATH_MAX];
	int got = __libc_full_path(name, path);
	if (got == 0)
		got = __libc_real_path(path, true, real, NULL);
	if (result(got) < 0)
		return NULL;
	return (to != NULL) ? strcpy(to, real) : strdup(real);
}
