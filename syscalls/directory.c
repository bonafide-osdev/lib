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

/* Add what's in part to path, one name at a time. (path is "", or it starts with a / and doesn't end with one) */
static bool add_names(char path[FILE_PATH_MAX], const char *part)
{
	size_t length = strlen(path);
	while (*part != '\0') {
		const size_t name = strcspn(part, "/");
		if (name == 2 && part[0] == '.' && part[1] == '.') {
			char *last = strrchr(path, '/');
			if (last != NULL)
				*last = '\0';
			length = strlen(path);
		} else if (name > 0 && !(name == 1 && part[0] == '.')) {
			if (length + 1 + name >= FILE_PATH_MAX)
				return false;
			path[length++] = '/';
			memcpy(path + length, part, name);
			length += name;
			path[length] = '\0';
		}
		part += name;
		part += (*part == '/');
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
	char path[FILE_PATH_MAX];
	struct stat s;
	const int bad = __libc_full_path(name, path);
	if (bad != 0) {
		errno = -bad;
		return -1;
	}
	/* (before it has any files it can't look. It's from whoever started it, which did) */
	if (__libc_has_files()) {
		if (stat(path, &s) != 0)
			return -1;
		if (!S_ISDIR(s.st_mode)) {
			errno = ENOTDIR;
			return -1;
		}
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
	(void)mode; /* (nothing says what can be written, until it's tried) */
	return stat(path, &s);
}
