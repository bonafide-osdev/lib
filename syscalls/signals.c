// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

/* Signals: see extra/signals.h */

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>

#include "sys/os.h"
#include "extra/program_io.h"
#include "extra/signals.h"

#define BIT(SIGNAL) ((sigset_t)1 << (SIGNAL))
#define STACK 0x20000

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; /* (for all of these) */
static pthread_cond_t handled = PTHREAD_COND_INITIALIZER; /* a handler has returned */
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER; /* there could be more pending */
static struct sigaction actions[NSIG];
static sigset_t blocked, pending;
static sigset_t running; /* whose handlers are */
static pthread_t runner[NSIG]; /* and which thread each is in */
static u32 times; /* how many have returned */
static cap_id signals_cap = { CAP_ALL };
static int (*kill_others)(int pid, int signal);

static bool is_signal(int sig)
{
	return sig > 0 && sig < NSIG;
}

static bool is_ignored(int sig, _sig_func_ptr handler)
{
	return handler == SIG_IGN || (handler == SIG_DFL
		&& (sig == SIGCHLD || sig == SIGCONT || sig == SIGURG || sig == SIGWINCH
		    || sig == SIGTSTP || sig == SIGTTIN || sig == SIGTTOU)); /* (nothing can be stopped) */
}

static __attribute__((noreturn)) void die(int sig)
{
	__program_ended(128 + sig, sig);
	process_exit();
}

/* Is this thread running a handler ? (With the lock) */
static bool in_handler(void)
{
	for (int i = 1; i < NSIG; i++) {
		if ((running & BIT(i)) && pthread_equal(runner[i], pthread_self()))
			return true;
	}
	return false;
}

/* Do what it's meant to, until there isn't another. While its handler runs, more of the same wait */
void __signal_arrived(int sig)
{
	if (!is_signal(sig))
		return;
	pthread_mutex_lock(&lock);
	pending |= BIT(sig);
	pthread_cond_broadcast(&changed); /* (sigwait could be waiting for it) */
	while ((pending & BIT(sig)) && !((blocked | running) & BIT(sig))) {
		struct sigaction *a = &actions[sig];
		const _sig_func_ptr handler = a->sa_handler;
		pending &= ~BIT(sig);
		if (is_ignored(sig, handler))
			break;
		if (handler == SIG_DFL)
			die(sig);
		running |= BIT(sig);
		runner[sig] = pthread_self();
		pthread_mutex_unlock(&lock);
		const int before = errno;
		handler(sig);
		errno = before;
		pthread_mutex_lock(&lock);
		running &= ~BIT(sig);
		times++;
		pthread_cond_broadcast(&handled);
	}
	pthread_mutex_unlock(&lock);
}

/* ---- Those from whoever started us ---- */

static int waiting; /* how many threads are waiting for one */
static int listeners; /* how many there are, with those that are running handlers */

static void got_signal(int sig)
{
	/* (what this program started has its own caps, so it's told by us. As it would be in a terminal) */
	if ((sig == SIGINT || sig == SIGQUIT) && kill_others != NULL)
		kill_others(0, sig);
	__signal_arrived(sig);
}

static bool start_waiting(void);

/* (another thread waits while this runs a handler, so that it only holds up more of the same) */
static void *wait_for_signals(void *unused)
{
	bool gone = false;
	(void)unused;
	while (!gone) {
		program_signal m;
		cap_id from = { __atomic_load_n(&signals_cap.id, __ATOMIC_ACQUIRE) };
		if (from.id == CAP_ALL)
			break;
		const size_t size = ipc_recv(&from, &m, sizeof(m), NULL, 0, true);
		gone = (size == 0);
		if (gone && __atomic_exchange_n(&signals_cap.id, CAP_ALL, __ATOMIC_ACQ_REL) == CAP_ALL)
			break; /* (another thread is telling us) */
		if (__atomic_sub_fetch(&waiting, 1, __ATOMIC_ACQ_REL) == 0 && !gone)
			start_waiting();
		if (gone)
			__signal_arrived(SIGHUP);
		else if (size == sizeof(m) && m.type == PROGRAM_SIGNAL)
			got_signal(m.signal);
		__atomic_add_fetch(&waiting, 1, __ATOMIC_ACQ_REL);
	}
	__atomic_sub_fetch(&listeners, 1, __ATOMIC_ACQ_REL);
	return NULL;
}

static bool start_waiting(void)
{
	pthread_t thread;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, STACK);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	__atomic_add_fetch(&waiting, 1, __ATOMIC_ACQ_REL);
	__atomic_add_fetch(&listeners, 1, __ATOMIC_ACQ_REL);
	const bool ok = pthread_create(&thread, &attr, wait_for_signals, NULL) == 0;
	if (!ok) {
		__atomic_sub_fetch(&waiting, 1, __ATOMIC_ACQ_REL);
		__atomic_sub_fetch(&listeners, 1, __ATOMIC_ACQ_REL);
	}
	return ok;
}

void __signals_from(cap_id cap)
{
	signals_cap = cap;
	start_waiting();
}

bool __signal_message(cap_id from, const void *message, size_t size)
{
	const program_signal *m = message;
	if (from.id == CAP_ALL || from.id != signals_cap.id)
		return false;
	if (size == sizeof(*m) && m->type == PROGRAM_SIGNAL)
		got_signal(m->signal);
	return true; /* (if it's gone, that thread finds out too) */
}

/* ---- exec ---- */

void __signals_hold(u32 *were_blocked, u32 *ignored)
{
	pthread_mutex_lock(&lock);
	*were_blocked = blocked;
	*ignored = 0;
	for (int i = 1; i < NSIG; i++) {
		if (actions[i].sa_handler == SIG_IGN)
			*ignored |= BIT(i);
	}
	blocked = ~(sigset_t)0;
	pthread_mutex_unlock(&lock);
}

cap_id __signals_leave(void)
{
	/* (a thread that's waiting for it gets nothing, and sees that it isn't because it's gone) */
	return (cap_id){ __atomic_exchange_n(&signals_cap.id, CAP_ALL, __ATOMIC_ACQ_REL) };
}

#define LEFT_TRIES 100 /* (of 5 ms. It's only that long if a handler is) */

u32 __signals_left(void)
{
	/* (one of those threads could have just got one) */
	pthread_mutex_lock(&lock);
	const int us = in_handler() ? 1 : 0;
	pthread_mutex_unlock(&lock);
	for (int i = 0; i < LEFT_TRIES && __atomic_load_n(&listeners, __ATOMIC_ACQUIRE) > us; i++)
		thread_sleep(5);
	pthread_mutex_lock(&lock);
	const u32 left = pending;
	pthread_mutex_unlock(&lock);
	return left;
}

void __signals_take(u32 now_blocked, u32 ignored)
{
	pthread_mutex_lock(&lock);
	blocked = now_blocked;
	for (int i = 1; i < NSIG; i++) {
		if (ignored & BIT(i))
			actions[i].sa_handler = SIG_IGN;
	}
	pthread_mutex_unlock(&lock);
}

/* ---- What programs call ---- */

static int fail(int reason)
{
	errno = reason;
	return -1;
}

int sigaction(int sig, const struct sigaction *new, struct sigaction *old)
{
	if (!is_signal(sig) || (new != NULL && (sig == SIGKILL || sig == SIGSTOP)))
		return fail(EINVAL);
	pthread_mutex_lock(&lock);
	if (old != NULL)
		*old = actions[sig];
	if (new != NULL) {
		actions[sig] = *new;
		if (is_ignored(sig, new->sa_handler))
			pending &= ~BIT(sig);
	}
	pthread_mutex_unlock(&lock);
	return 0;
}

_sig_func_ptr signal(int sig, _sig_func_ptr handler)
{
	const struct sigaction new = { .sa_handler = handler };
	struct sigaction old;
	return sigaction(sig, &new, &old) == 0 ? old.sa_handler : SIG_ERR;
}

_sig_func_ptr _signal_r(struct _reent *r, int sig, _sig_func_ptr handler)
{
	(void)r;
	return signal(sig, handler);
}

void __libc_set_kill(int (*others)(int pid, int signal))
{
	kill_others = others;
}

int signal_kill(int *error, int pid, int sig)
{
	int got = 0;
	if (sig < 0 || sig >= NSIG) {
		*error = EINVAL;
		return -1;
	}
	if (pid != getpid()) {
		got = (kill_others != NULL) ? kill_others(pid, sig) : -ESRCH;
		if (pid != 0 && got < 0) {
			*error = -got;
			return -1;
		}
	}
	if ((pid == getpid() || pid == 0) && sig != 0) { /* (raise is this too) */
		if (sig == SIGKILL)
			die(sig);
		__signal_arrived(sig);
	}
	return 0;
}

/* Those that aren't blocked now, and came while they were */
static void do_pending(void)
{
	for (int i = 1; i < NSIG; i++) {
		pthread_mutex_lock(&lock);
		const bool now = pending & ~blocked & BIT(i);
		pthread_mutex_unlock(&lock);
		if (now)
			__signal_arrived(i);
	}
}

int sigprocmask(int how, const sigset_t *set, sigset_t *old)
{
	pthread_mutex_lock(&lock);
	if (old != NULL)
		*old = blocked;
	if (set != NULL) {
		if (how == SIG_BLOCK)
			blocked |= *set;
		else if (how == SIG_UNBLOCK)
			blocked &= ~*set;
		else if (how == SIG_SETMASK)
			blocked = *set;
		blocked &= ~(BIT(SIGKILL) | BIT(SIGSTOP));
		/* (once this returns, none of their handlers are running. In other systems they couldn't be) */
		while ((running & blocked) && !in_handler())
			pthread_cond_wait(&handled, &lock);
	}
	pthread_mutex_unlock(&lock);
	do_pending();
	return 0;
}

int pthread_sigmask(int how, const sigset_t *set, sigset_t *old)
{
	return sigprocmask(how, set, old); /* (they're the whole program's) */
}

int sigpending(sigset_t *set)
{
	pthread_mutex_lock(&lock);
	*set = pending;
	pthread_mutex_unlock(&lock);
	return 0;
}

/* Wait for a handler to be run, with these blocked meanwhile */
int sigsuspend(const sigset_t *set)
{
	sigset_t before;
	pthread_mutex_lock(&lock);
	const u32 start = times;
	pthread_mutex_unlock(&lock);
	sigprocmask(SIG_SETMASK, set, &before);
	pthread_mutex_lock(&lock);
	while (times == start)
		pthread_cond_wait(&handled, &lock);
	pthread_mutex_unlock(&lock);
	sigprocmask(SIG_SETMASK, &before, NULL);
	return fail(EINTR);
}

/* Wait for one of these, which have to be blocked, instead of having its handler run */
int sigwait(const sigset_t *set, int *sig)
{
	pthread_mutex_lock(&lock);
	while (!(pending & *set))
		pthread_cond_wait(&changed, &lock);
	*sig = __builtin_ctzl(pending & *set);
	pending &= ~BIT(*sig);
	pthread_mutex_unlock(&lock);
	return 0;
}

int pause(void)
{
	sigset_t now;
	sigprocmask(SIG_BLOCK, NULL, &now);
	return sigsuspend(&now);
}

/* ---- alarm ---- */

static u32 alarm_number; /* (it's changed, and the thread of the last one does nothing) */
static u64 alarm_at;

static void *ring(void *number)
{
	u64 now, end;
	pthread_mutex_lock(&lock);
	end = alarm_at;
	pthread_mutex_unlock(&lock);
	while (get_time(&now) && now < end)
		thread_sleep((end - now) * 10 < 200 ? (end - now) * 10 : 200);
	pthread_mutex_lock(&lock);
	const bool still = alarm_number == (u32)(pointer)number && alarm_at != 0;
	if (still)
		alarm_at = 0;
	pthread_mutex_unlock(&lock);
	if (still)
		__signal_arrived(SIGALRM);
	return NULL;
}

unsigned alarm(unsigned seconds)
{
	u64 now = 0;
	pthread_t thread;
	pthread_attr_t attr;
	get_time(&now);
	pthread_mutex_lock(&lock);
	const unsigned left = (alarm_at > now) ? (alarm_at - now + 99) / 100 : 0;
	const u32 number = ++alarm_number;
	alarm_at = (seconds > 0) ? now + seconds * 100ULL : 0;
	pthread_mutex_unlock(&lock);
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, STACK);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (seconds > 0)
		pthread_create(&thread, &attr, ring, (void *)(pointer)number);
	return left;
}
