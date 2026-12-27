/* What a program that was started by another says to it: see
 * extra/program_io.h. */

#include <errno.h>
#include <pthread.h>
#include <string.h>

#include "sys/os.h"
#include "extra/child_files.h"
#include "extra/program_io.h"
#include "extra/stdio_hooks.h"

static cap_id connection = { CAP_ALL };
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static union {
	program_io io;
	char space[sizeof(program_io) + PROGRAM_IO_MAX];
} m;

/* Send what's in m, and get the answer. (With the lock) Returns the answer's length, or -EIO or another of errno's */
static int talk(u32 type, int fd, size_t length, size_t data)
{
	m.io.type = type;
	m.io.data_length = sizeof(program_io) - 2 * sizeof(u32) + data;
	m.io.length = length;
	m.io.status = fd;
	cap_id from = connection;
	size_t size = 0;
	if (connection.id != CAP_ALL && ipc_reply(connection, &m, sizeof(program_io) + data, NULL, 0))
		size = ipc_recv(&from, &m, sizeof(m), NULL, 0, true);
	if (size < sizeof(program_io) || m.io.type != type || m.io.length > PROGRAM_IO_MAX)
		return -EIO;
	return m.io.status < 0 ? m.io.status : (int)m.io.length;
}

/* (with the lock) Let other threads have a turn while this one waits. tries is how many times it's been */
static void wait_more(int *tries)
{
	pthread_mutex_unlock(&lock);
	if (*tries < 20)
		yield();
	else
		thread_sleep(*tries < 200 ? 1 : 5);
	++*tries;
	pthread_mutex_lock(&lock);
}

int __program_write(int fd, const void *from, size_t count, bool wait)
{
	size_t done = 0;
	int got = 0, tries = 0;
	pthread_mutex_lock(&lock);
	while (done < count) {
		const size_t part = (count - done < PROGRAM_IO_MAX) ? count - done : PROGRAM_IO_MAX;
		memcpy(m.io.data, (const char *)from + done, part);
		got = talk(PROGRAM_WRITE, fd, part, part);
		if (got == -PROGRAM_LATER && wait) {
			wait_more(&tries);
			continue;
		}
		if (got <= 0 || (size_t)got > part)
			break;
		done += got;
		tries = 0;
	}
	pthread_mutex_unlock(&lock);
	return (done == 0 && got < 0) ? got : (int)done;
}

int __program_read(int fd, void *to, size_t max, bool wait)
{
	pthread_mutex_lock(&lock);
	const size_t most = (max < PROGRAM_IO_MAX) ? max : PROGRAM_IO_MAX;
	int got, tries = 0;
	while ((got = talk(PROGRAM_READ, fd, most, 0)) == -PROGRAM_LATER && wait)
		wait_more(&tries);
	if (got > (int)most)
		got = -EIO;
	if (got > 0)
		memcpy(to, m.io.data, got);
	pthread_mutex_unlock(&lock);
	return got;
}

s64 __program_seek(int fd, s64 pos, int whence)
{
	program_seek s = { .at = pos, .whence = whence };
	pthread_mutex_lock(&lock);
	memcpy(m.io.data, &s, sizeof(s));
	const int got = talk(PROGRAM_SEEK, fd, sizeof(s), sizeof(s));
	memcpy(&s, m.io.data, sizeof(s));
	pthread_mutex_unlock(&lock);
	return got < 0 ? got : got == sizeof(s) ? s.at : -EIO;
}

void __program_close(int fd)
{
	pthread_mutex_lock(&lock);
	talk(PROGRAM_CLOSE, fd, 0, 0);
	pthread_mutex_unlock(&lock);
}

/* The terminal, which can be any of what we were given */
static int terminal_in = 0, terminal_out = 1;

static bool io_write(const void *data, size_t length)
{
	return __program_write(terminal_out, data, length, true) >= 0;
}

static size_t io_read(void *data, size_t max)
{
	const int got = __program_read(terminal_in, data, max, true);
	return got > 0 ? got : 0;
}

static const stdio_hooks io_hooks = { .write = io_write, .read = io_read };

/* files is NULL if all it has is stdin, stdout and stderr */
void __program_connected(cap_id cap, const char *files)
{
	connection = cap;
	__libc_set_first_stdio(&io_hooks);
	if (files == NULL)
		return;
	const char *terminal = strchr(files, FILE_TYPE_TERMINAL);
	if (terminal != NULL) {
		terminal_in = terminal_out = terminal - files;
		if (terminal_out == 0)
			terminal_out = (files[1] == FILE_TYPE_TERMINAL) ? 1 : (files[1] != '\0' && files[2] == FILE_TYPE_TERMINAL) ? 2 : 0;
	}
	__files_given(files);
}

/* (another of its threads could still be running, so it's disconnected too) */
void __program_ended(int status, int signal)
{
	if (connection.id == CAP_ALL)
		return;
	program_io ended = { PROGRAM_ENDED, sizeof(ended) - 2 * sizeof(u32), signal, status };
	ipc_reply(connection, &ended, sizeof(ended), NULL, 0);
	cap_destroy(connection);
	connection.id = CAP_ALL;
}
