/* What a program that was started by another says to it: see
 * extra/program_io.h. */

#include <pthread.h>
#include <string.h>

#include "sys/os.h"
#include "extra/program_io.h"
#include "extra/stdio_hooks.h"

static cap_id connection = { CAP_ALL };
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static union {
	program_io io;
	char space[sizeof(program_io) + PROGRAM_IO_MAX];
} m;

/* Send what's in m, and get the answer. (With the lock) */
static bool talk(u32 type, size_t length, size_t data)
{
	m.io.type = type;
	m.io.data_length = sizeof(program_io) - 2 * sizeof(u32) + data;
	m.io.length = length;
	m.io.status = 0;
	cap_id from = connection;
	size_t size = 0;
	if (connection.id != CAP_ALL && ipc_reply(connection, &m, sizeof(program_io) + data, NULL, 0))
		size = ipc_recv(&from, &m, sizeof(m), NULL, 0, true);
	return size >= sizeof(program_io) && m.io.type == type && m.io.length <= size - sizeof(program_io);
}

static bool io_write(const void *data, size_t length)
{
	bool ok = true;
	pthread_mutex_lock(&lock);
	for (size_t done = 0; done < length && ok;) {
		const size_t part = (length - done < PROGRAM_IO_MAX) ? length - done : PROGRAM_IO_MAX;
		memcpy(m.io.data, (const char *)data + done, part);
		ok = talk(PROGRAM_WRITE, part, part);
		done += part;
	}
	pthread_mutex_unlock(&lock);
	return ok;
}

/* (nothing else can be printed while this waits) */
static size_t io_read(void *data, size_t max)
{
	pthread_mutex_lock(&lock);
	const size_t most = (max < PROGRAM_IO_MAX) ? max : PROGRAM_IO_MAX;
	const size_t length = (talk(PROGRAM_READ, most, 0) && m.io.length <= most) ? m.io.length : 0;
	memcpy(data, m.io.data, length);
	pthread_mutex_unlock(&lock);
	return length;
}

static const stdio_hooks io_hooks = { .write = io_write, .read = io_read };

void __program_connected(cap_id cap)
{
	connection = cap;
	__libc_set_first_stdio(&io_hooks);
}

/* (another of its threads could still be running, so it's disconnected too) */
void __program_ended(int status)
{
	if (connection.id == CAP_ALL)
		return;
	program_io ended = { PROGRAM_ENDED, sizeof(ended) - 2 * sizeof(u32), 0, status };
	ipc_reply(connection, &ended, sizeof(ended), NULL, 0);
	cap_destroy(connection);
	connection.id = CAP_ALL;
}
