// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* The directory that a program's in. Only libc knows that there is one: everything else gets whole paths */

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "extra/file_hooks.h"

static char current[FILE_PATH_MAX] = "/";
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* Add what's in names to path. (path is "", or it starts with a / and doesn't end with one.) What's in path has no
 * links in it, so .. can take out the last of that. But after something from names, only VFS knows what's above it */
static bool add_names(char path[FILE_PATH_MAX], const char *names)
{
	size_t length = strlen(path);
	bool known = true;
	while (*names != '\0') {
		const size_t name = strcspn(names, "/");
		const bool up = (name == 2 && names[0] == '.' && names[1] == '.');
		if (up && known) {
			char *last = strrchr(path, '/');
			if (last != NULL)
				*last = '\0';
			length = strlen(path);
		} else if (name > 0 && !(name == 1 && names[0] == '.')) {
			if (length + 1 + name >= FILE_PATH_MAX)
				return false;
			path[length++] = '/';
			memcpy(path + length, names, name);
			length += name;
			path[length] = '\0';
			known = false;
		}
		names += name;
		names += (*names == '/');
	}
	return true;
}

int __libc_full_path_from(const char *directory, const char *name, char path[FILE_PATH_MAX])
{
	char mount[FILE_PATH_MAX] = "";
	path[0] = '\0';
	if (name[0] == '\0')
		return -ENOENT;
	if (name[0] == ':') { /* (:home:/dir is /home/dir) */
		const char *end = strchr(name + 1, ':');
		if (end == NULL)
			return -ENOENT;
		if ((size_t)(end - name) > sizeof(mount))
			return -ENAMETOOLONG;
		memcpy(mount, name + 1, end - name - 1);
		name = end + 1;
	} else if (name[0] != '/') {
		strcpy(mount, directory);
	}
	if (!add_names(path, mount) || !add_names(path, name))
		return -ENAMETOOLONG;
	if (path[0] == '\0')
		strcpy(path, "/");
	return 0;
}

int __libc_full_path(const char *name, char path[FILE_PATH_MAX])
{
	char directory[FILE_PATH_MAX];
	getcwd(directory, sizeof(directory));
	return __libc_full_path_from(directory, name, path);
}

int chdir(const char *name)
{
	char path[FILE_PATH_MAX], real[FILE_PATH_MAX];
	int got = __libc_full_path(name, path);
	/* (before it has any files it can't look. It's from whoever started it, which did) */
	if (got == 0 && __libc_has_files()) {
		got = __libc_real_path(path, true, real, NULL);
		strcpy(path, got >= 0 ? real : "");
		got = (got == FILE_IS_FILE) ? -ENOTDIR : got;
	}
	if (got < 0) {
		errno = -got;
		return -1;
	}
	pthread_mutex_lock(&lock);
	strcpy(current, path);
	pthread_mutex_unlock(&lock);
	return 0;
}

char *getcwd(char *to, size_t size)
{
	if (to == NULL && (to = malloc(size = FILE_PATH_MAX)) == NULL)
		return NULL;
	pthread_mutex_lock(&lock);
	const bool fits = strlen(current) < size;
	if (fits)
		strcpy(to, current);
	pthread_mutex_unlock(&lock);
	if (!fits) {
		errno = ERANGE;
		return NULL;
	}
	return to;
}

int access(const char *path, int mode)
{
	struct stat s;
	if (stat(path, &s) < 0)
		return -1;
	const uid_t user = getuid();
	const int shift = (s.st_uid == user) ? 6 : (s.st_gid == getgid()) ? 3 : 0;
	if (user != 0 && ((s.st_mode >> shift) & mode & 7) != (mode_t)(mode & 7)) {
		errno = EACCES;
		return -1;
	}
	return 0; /* (it could still be on something that's read-only) */
}
