// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* What a program that was started by another says to it: see
 * extra/program_io.h. */

#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#include "sys/os.h"
#include "extra/child_files.h"
#include "extra/children.h"
#include "extra/file_hooks.h"
#include "extra/program_io.h"
#include "extra/signals.h"
#include "extra/stdio_hooks.h"

static cap_id connection = { CAP_ALL };
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static union {
	program_io io;
	char space[sizeof(program_io) + PROGRAM_IO_MAX];
} m;

/* Send what's in m, and get the answer. (With the lock) Returns the answer's length, or -EIO or another of errno's */
static int talk_with(u32 type, int fd, size_t length, size_t data, cap_id *cap)
{
	m.io.type = type;
	m.io.data_length = sizeof(program_io) - 2 * sizeof(u32) + data;
	m.io.length = length;
	m.io.status = fd;
	cap_id from = connection;
	size_t size = 0;
	if (connection.id != CAP_ALL && ipc_reply(connection, &m, sizeof(program_io) + data, cap, cap != NULL ? 1 : 0))
		size = ipc_recv(&from, &m, sizeof(m), NULL, 0, true);
	if (size < sizeof(program_io) || m.io.type != type || m.io.length > PROGRAM_IO_MAX)
		return -EIO;
	return m.io.status < 0 ? m.io.status : (int)m.io.length;
}

static int talk(u32 type, int fd, size_t length, size_t data)
{
	return talk_with(type, fd, length, data, NULL);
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

/* ---- exec, in the old program ---- */

static cap_id next = { CAP_ALL }; /* the new one */

bool __program_can_be_replaced(void)
{
	return connection.id != CAP_ALL && __files_can_move();
}

static int give(void *message, size_t size, cap_id *cap)
{
	program_file answer;
	cap_id from = next;
	if (!ipc_reply(next, message, size, cap, cap != NULL ? 1 : 0) || ipc_recv(&from, &answer, sizeof(answer), NULL, 0, true) != sizeof(answer))
		return -EIO;
	return answer.status;
}

/* (with the lock) */
static void close_given(int fd)
{
	talk(PROGRAM_CLOSE, fd, 0, 0);
}

#define LOCK_TRIES 50 /* (of 10 ms) */

/* (another thread can have it for as long as nobody types anything) */
static bool try_lock(void)
{
	for (int i = 0; i < LOCK_TRIES; i++) {
		if (pthread_mutex_trylock(&lock) == 0)
			return true;
		thread_sleep(10);
	}
	return false;
}

/* Say what there is. If it can't have it all, this one has to go on as it was */
static bool give_all(void)
{
	return __children_move(give) == 0 && __files_move(give) == 0 && try_lock();
}

void __program_replace(cap_id to, cap_id process)
{
	program_become b = { .type = PROGRAM_BECOME, .data_length = sizeof(b) - 2 * sizeof(u32),
		.terminal_in = terminal_in, .terminal_out = terminal_out };
	next = to;
	if (!__children_hold())
		return;
	if (!give_all()) {
		__children_release();
		return;
	}
	/* (from here there's no way back. If whoever started us is gone, the new one finds that out) */
	b.alarm = alarm(0);
	__signals_hold(&b.blocked, &b.ignored);
	talk_with(PROGRAM_REPLACED, 0, 0, 0, &process);
	__files_leave(close_given);
	cap_id caps[2] = { connection, __signals_leave() };
	connection.id = CAP_ALL;
	ipc_reply(next, &b, sizeof(b), caps, caps[1].id != CAP_ALL ? 2 : 1);
	b.type = PROGRAM_PENDING;
	b.set = __signals_left(); /* (no more can come, now that it has that cap. What we started could still be sent them) */
	__children_leave(give);
	ipc_reply(next, &b, sizeof(b), NULL, 0);
	process_exit();
}

/* ---- and in the new one ---- */

union taken {
	program_file file;
	program_become become;
	program_child child;
	program_pipe pipe;
	program_share share;
	program_child_cap cap;
	program_child_asked asked;
	char space[sizeof(program_child_asked) + FILE_PATH_MAX + PROGRAM_IO_MAX];
};

/* Returns the answer's status, or 1 if it isn't one of these */
static int take(const union taken *got, size_t size, cap_id cap)
{
	child_files *files;
	if (size > offsetof(program_file, path) && got->file.type == PROGRAM_FILE)
		return __files_taken(&got->file, size);
	if (size == sizeof(got->child) && got->child.type == PROGRAM_CHILD)
		return __child_taken(&got->child);
	if (size >= sizeof(got->pipe) && got->pipe.type == PROGRAM_PIPE)
		return __files_pipe_taken(&got->pipe, size);
	if (size == sizeof(got->share) && got->share.type == PROGRAM_SHARE) {
		if (!__children_files(got->share.child, &files) || files == NULL)
			return -EINVAL;
		__files_shared(files, got->share.fds);
		return 0;
	}
	if (size == sizeof(got->cap) && got->cap.type == PROGRAM_CHILD_CAP)
		return __child_cap_taken(&got->cap, cap);
	if (size >= sizeof(got->asked) && got->asked.type == PROGRAM_CHILD_ASKED)
		return __child_asked(&got->asked, size, cap);
	return 1;
}

void __program_take_over(cap_id old)
{
	union taken got;
	cap_id signals = { 0 };
	__child_files_use(NULL); /* (all that it has comes from the other one) */
	while (1) {
		cap_id from = old, caps[2] = { { 0 }, { 0 } };
		const size_t size = ipc_recv(&from, &got, sizeof(got), caps, 2, true);
		const int status = take(&got, size, caps[0]);
		if (status <= 0) {
			got.file.status = status;
			got.file.data_length = sizeof(got.file) - 2 * sizeof(u32);
			ipc_reply(old, &got, sizeof(got.file), NULL, 0);
		} else if (size == sizeof(got.become) && got.become.type == PROGRAM_BECOME && caps[0].id != 0) {
			__program_connected(caps[0], NULL);
			terminal_in = got.become.terminal_in;
			terminal_out = got.become.terminal_out;
			__signals_take(got.become.blocked, got.become.ignored);
			signals = caps[1];
			alarm(got.become.alarm);
		} else if (size == sizeof(got.become) && got.become.type == PROGRAM_PENDING) {
			break;
		} else {
			process_exit(); /* (it couldn't, or it's been killed) */
		}
	}
	cap_destroy(old);
	__files_all_taken();
	__children_taken();
	if (signals.id != 0) /* (what was started is sent some of them too, so it had to be here first) */
		__signals_from(signals);
	for (int i = 1; i < 32; i++) {
		if (got.become.set & (1u << i))
			__signal_arrived(i);
	}
}
