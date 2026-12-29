// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* What this program has started: see extra/children.h. A thread for each does what it asks (reading and writing the
 * files that this program gave it) until it ends */

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "sys/os.h"
#include "extra/children.h"
#include "extra/signals.h"

#define STACK 0x10000
#define FIRST_PRETEND 0x40000000 /* (loader's start from 1) */

struct child {
	struct child *next;
	program program;
	child_files *files;
	bool ended;
	bool killed; /* SIGKILL was sent */
	int status; /* (waitpid's) */
	pthread_mutex_t busy; /* (for the rest. A thread that has it can wait for lock, but not the other way around) */
	bool held; /* for exec */
	bool over; /* it has said that it's ending, or it's gone: only its process is left */
	bool moved; /* another process has it */
	bool left; /* and nothing here is looking after it now */
	program_child_asked *asked; /* what it had asked for by then, which hasn't been answered */
	size_t asked_size;
	cap_id asked_with;
};

static struct child *children; /* (the newest is last) */
static int pretend; /* how many there have been */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; /* (for those, and what's in them) */
static pthread_cond_t ended = PTHREAD_COND_INITIALIZER; /* one of them has */

bool __program_signal(const program *p, int signal)
{
	program_signal m = { PROGRAM_SIGNAL, sizeof(m) - 2 * sizeof(u32), signal };
	return p->signals.id != 0 && ipc_reply(p->signals, &m, sizeof(m), NULL, 0);
}

void __program_forget(program *p)
{
	if (p->connection.id != 0) /* (vfork's can be pretend ones) */
		cap_destroy(p->connection);
	if (p->signals.id != 0)
		cap_destroy(p->signals);
	if (p->process.id != 0)
		cap_destroy(p->process);
}

/* (with the lock) */
static void add(struct child *c)
{
	struct child **last = &children;
	while (*last != NULL)
		last = &(*last)->next;
	*last = c;
}

static struct child *new_child(void)
{
	struct child *c = calloc(1, sizeof(*c));
	if (c != NULL)
		pthread_mutex_init(&c->busy, NULL);
	return c;
}

/* ---- What they ask for ---- */

/* Do one thing for it, and send the answer. m has room for PROGRAM_IO_MAX of data */
static void serve(struct child *c, program_io *m, size_t size)
{
	size_t data = 0;
	int got = -EINVAL;
	program_seek s;
	if (m->type == PROGRAM_REPLACED) {
		got = 0; /* (act has done it) */
	} else if (m->type == PROGRAM_WRITE && m->length <= size - sizeof(*m)) {
		got = __child_files_write(c->files, m->status, m->data, m->length);
	} else if (m->type == PROGRAM_READ) {
		got = __child_files_read(c->files, m->status, m->data, (m->length < PROGRAM_IO_MAX) ? m->length : PROGRAM_IO_MAX);
		data = (got > 0) ? got : 0;
	} else if (m->type == PROGRAM_SEEK && size == sizeof(*m) + sizeof(s)) {
		memcpy(&s, m->data, sizeof(s));
		s.at = __child_files_seek(c->files, m->status, s.at, s.whence);
		got = (s.at < 0) ? (int)s.at : (int)sizeof(s);
		data = sizeof(s);
		memcpy(m->data, &s, sizeof(s));
	} else if (m->type == PROGRAM_CLOSE) {
		got = __child_files_close(c->files, m->status);
	}
	m->status = (got < 0) ? got : 0;
	m->length = (got < 0) ? 0 : got;
	m->data_length = sizeof(*m) - 2 * sizeof(u32) + data;
	ipc_reply(c->program.connection, m, sizeof(*m) + data, NULL, 0); /* (if it's gone, ipc_recv says so) */
}

/* Another process has taken its place */
static void replaced(struct child *c, cap_id process)
{
	pthread_mutex_lock(&lock);
	const cap_id old = c->program.process;
	c->program.process = process;
	if (c->killed) /* (it was already on its way) */
		process_destroy(process);
	pthread_mutex_unlock(&lock);
	cap_destroy(old);
}

#define NOT_OVER -1
#define NEVER_SAID -2

/* Do something about what came from it. Returns its status, if that's the last thing, or one of those */
static int act(struct child *c, program_io *m, size_t size, cap_id with)
{
	if (with.id != 0 && size >= sizeof(*m) && m->type == PROGRAM_REPLACED)
		replaced(c, with);
	else if (with.id != 0)
		cap_destroy(with); /* (nothing else has one) */
	if (size < sizeof(*m))
		return NEVER_SAID;
	if (m->type == PROGRAM_ENDED)
		return (m->length != 0) ? (int)(m->length & 0x7f) : (m->status & 0xff) << 8;
	serve(c, m, size);
	return NOT_OVER;
}

/* It isn't ours now, but we got this from it first */
static void keep(struct child *c, const program_io *m, size_t size, cap_id with)
{
	c->asked = calloc(1, sizeof(*c->asked) + size);
	if (c->asked == NULL)
		return;
	memcpy(&c->asked->io, m, size);
	c->asked_size = size;
	c->asked_with = with;
}

static void *look_after(void *param)
{
	struct child *c = param;
	union {
		program_io io;
		char space[sizeof(program_io) + PROGRAM_IO_MAX];
	} m;
	int status = NOT_OVER;
	cap_id with = c->asked_with;
	size_t size = c->asked_size; /* (it asked the program whose place this one took) */
	if (size > 0) {
		memcpy(&m, &c->asked->io, size);
		free(c->asked);
		c->asked = NULL;
		c->asked_size = 0;
	}
	while (status == NOT_OVER) {
		if (size == 0) {
			cap_id from = c->program.connection;
			with.id = 0;
			size = ipc_recv(&from, &m, sizeof(m), &with, 1, true);
		}
		pthread_mutex_lock(&c->busy);
		if (c->moved) {
			if (size > 0)
				keep(c, &m.io, size, with);
			c->left = true;
			pthread_mutex_unlock(&c->busy);
			return NULL;
		}
		status = act(c, &m.io, size, with);
		c->over = (status != NOT_OVER);
		pthread_mutex_unlock(&c->busy);
		size = 0;
	}
	__child_files_free(c->files); /* (whatever reads the other end of a pipe finds out) */
	c->files = NULL;
	/* Its process's cap says when all of it has gone */
	cap_id process = c->program.process;
	ipc_recv(&process, &m, sizeof(m), NULL, 0, true);
	pthread_mutex_lock(&lock);
	c->status = (status != NEVER_SAID) ? status : c->killed ? SIGKILL : SIGSEGV;
	c->ended = true;
	pthread_cond_broadcast(&ended);
	pthread_mutex_unlock(&lock);
	__signal_arrived(SIGCHLD);
	return NULL;
}

static bool start_looking(struct child *c)
{
	pthread_t thread;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, STACK);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	return pthread_create(&thread, &attr, look_after, c) == 0;
}

/* ---- Signals ---- */

/* pid is one of them, or 0 for them all */
static int kill_child(int pid, int signal)
{
	int result = -ESRCH;
	pthread_mutex_lock(&lock);
	for (struct child *c = children; c != NULL; c = c->next) {
		if (pid != 0 && (int)c->program.pid != pid)
			continue;
		result = 0;
		if (c->ended || signal == 0)
			continue;
		if (signal == SIGKILL) {
			c->killed = true;
			process_destroy(c->program.process);
		} else {
			__program_signal(&c->program, signal);
		}
	}
	pthread_mutex_unlock(&lock);
	return result;
}

/* ---- Starting one ---- */

int __child_start(child_files *files, int (*start)(const void *with, program *p), const void *with, int *pid)
{
	struct child *c = new_child();
	if (c == NULL)
		return ENOMEM;
	c->files = files;
	/* (nothing can look for it, or be told that it's ended, until it's in the list) */
	pthread_mutex_lock(&lock);
	int result = start(with, &c->program);
	if (result == 0 && !start_looking(c)) {
		process_destroy(c->program.process);
		__program_forget(&c->program);
		result = EAGAIN;
	}
	if (result == 0) {
		__libc_set_kill(kill_child);
		add(c);
		if (pid != NULL)
			*pid = c->program.pid;
	}
	pthread_mutex_unlock(&lock);
	if (result != 0)
		free(c);
	return result;
}

int __child_pretend(int status)
{
	struct child *c = new_child();
	if (c == NULL)
		return -1;
	c->ended = true;
	c->status = status;
	pthread_mutex_lock(&lock);
	const int pid = FIRST_PRETEND + pretend++;
	c->program.pid = pid;
	add(c);
	pthread_mutex_unlock(&lock);
	return pid;
}

/* ---- Waiting for one ---- */

pid_t waitpid(pid_t pid, int *status, int options)
{
	pthread_mutex_lock(&lock);
	while (1) {
		bool any = false;
		for (struct child **at = &children; *at != NULL; at = &(*at)->next) {
			struct child *c = *at;
			if (pid > 0 && (pid_t)c->program.pid != pid)
				continue;
			any = true;
			if (c->ended) {
				*at = c->next;
				pthread_mutex_unlock(&lock);
				const pid_t was = c->program.pid;
				if (status != NULL)
					*status = c->status;
				__program_forget(&c->program);
				free(c);
				return was;
			}
		}
		if (!any || (options & WNOHANG)) {
			pthread_mutex_unlock(&lock);
			if (!any)
				errno = ECHILD;
			return any ? 0 : -1;
		}
		pthread_cond_wait(&ended, &lock);
	}
}

pid_t wait(int *status)
{
	return waitpid(-1, status, 0);
}

/* ---- exec, in the old program ---- */

#define TRIES 100 /* (of 5 ms) */

/* (with the lock) false: one of them has to be waited for */
static bool hold_all(void)
{
	bool all = true;
	for (struct child *c = children; c != NULL; c = c->next) {
		if (c->ended || c->held)
			continue;
		c->held = (pthread_mutex_trylock(&c->busy) == 0);
		if (c->held && c->over) { /* (it won't be long) */
			pthread_mutex_unlock(&c->busy);
			c->held = false;
		}
		all &= c->held;
	}
	return all;
}

bool __children_hold(void)
{
	for (int i = 0; i < TRIES; i++) {
		pthread_mutex_lock(&lock);
		const bool all = hold_all();
		pthread_mutex_unlock(&lock);
		if (all)
			return true;
		thread_sleep(5);
	}
	__children_release();
	return false;
}

void __children_release(void)
{
	pthread_mutex_lock(&lock);
	for (struct child *c = children; c != NULL; c = c->next) {
		if (c->held) {
			c->held = false;
			pthread_mutex_unlock(&c->busy);
		}
	}
	pthread_mutex_unlock(&lock);
}

static struct child *find(int number)
{
	struct child *c = children;
	for (; c != NULL && number > 0; number--)
		c = c->next;
	return c;
}

bool __children_files(int child, child_files **files)
{
	const struct child *c = find(child);
	*files = (c != NULL) ? c->files : NULL;
	return c != NULL;
}

int __children_move(program_give give)
{
	int got = 0;
	for (struct child *c = children; c != NULL && got == 0; c = c->next) {
		program_child m = { PROGRAM_CHILD, sizeof(m) - 2 * sizeof(u32), c->program.pid, c->status, c->ended };
		got = give(&m, sizeof(m), NULL);
	}
	return got;
}

/* It can't be moved while there's a cap waiting for it. Its thread gets that (and keeps it: see look_after), so try again */
static bool give_cap(const struct child *c, int number, int which, cap_id cap, program_give give)
{
	for (int i = 0; i < TRIES; i++) {
		program_child_cap m = { PROGRAM_CHILD_CAP, sizeof(m) - 2 * sizeof(u32), number, which, c->killed };
		const int got = give(&m, sizeof(m), &cap);
		if (got != -EAGAIN)
			return got == 0;
		thread_sleep(5);
	}
	return false;
}

static void leave(struct child *c, int number, program_give give)
{
	give_cap(c, number, CHILD_CONNECTION, c->program.connection, give);
	c->moved = true;
	c->held = false;
	pthread_mutex_unlock(&c->busy);
	/* (its thread gets nothing now, or it got something before that) */
	bool left = false;
	for (int i = 0; i < TRIES && !left; i++) {
		pthread_mutex_lock(&c->busy);
		left = c->left;
		pthread_mutex_unlock(&c->busy);
		if (!left)
			thread_sleep(1);
	}
	if (left && c->asked != NULL) {
		const size_t size = offsetof(program_child_asked, io) + c->asked_size;
		c->asked->type = PROGRAM_CHILD_ASKED;
		c->asked->data_length = size - 2 * sizeof(u32);
		c->asked->child = number;
		give(c->asked, size, (c->asked_with.id != 0) ? &c->asked_with : NULL);
	}
	if (c->program.signals.id != 0)
		give_cap(c, number, CHILD_SIGNALS, c->program.signals, give);
	give_cap(c, number, CHILD_PROCESS, c->program.process, give);
}

void __children_leave(program_give give)
{
	int number = 0;
	pthread_mutex_lock(&lock); /* (nothing else will want it again) */
	for (struct child *c = children; c != NULL; c = c->next, number++) {
		if (c->held)
			leave(c, number, give);
	}
}

/* ---- and in the new one ---- */

int __child_taken(const program_child *m)
{
	struct child *c = new_child();
	if (c == NULL)
		return -ENOMEM;
	c->files = m->ended ? NULL : __child_files_new();
	if (!m->ended && c->files == NULL) {
		free(c);
		return -ENOMEM;
	}
	c->program.pid = m->pid;
	c->status = m->status;
	c->ended = m->ended;
	if (m->pid >= FIRST_PRETEND && m->pid - FIRST_PRETEND >= pretend)
		pretend = m->pid - FIRST_PRETEND + 1;
	add(c);
	return 0;
}

int __child_cap_taken(const program_child_cap *m, cap_id cap)
{
	struct child *c = find(m->child);
	if (c == NULL || m->which >= CHILD_CAPS)
		return -EINVAL;
	if (cap.id == 0)
		return -EAGAIN;
	c->killed = m->killed;
	*(m->which == CHILD_CONNECTION ? &c->program.connection : m->which == CHILD_SIGNALS ? &c->program.signals : &c->program.process) = cap;
	return 0;
}

int __child_asked(const program_child_asked *a, size_t size, cap_id with)
{
	struct child *c = find(a->child);
	if (c == NULL || size < sizeof(*a) || size > sizeof(*a) + PROGRAM_IO_MAX)
		return -EINVAL;
	keep(c, &a->io, size - offsetof(program_child_asked, io), with);
	return (c->asked != NULL) ? 0 : -ENOMEM;
}

void __children_taken(void)
{
	if (children != NULL)
		__libc_set_kill(kill_child);
	for (struct child *c = children; c != NULL; c = c->next) {
		if (!c->ended && !start_looking(c)) /* (nobody could answer it) */
			process_destroy(c->program.process);
	}
}
