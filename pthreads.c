// POSIX threads, on top of the system calls. newlib's pthread.h and sys/_pthreadtypes.h
// declare them. What's waited for here is looked at again each time that this thread
// gets to run: the kernels have nothing to sleep on yet.
// (Not here: cancelling, and most attributes)

#include <errno.h>
#include <pthread.h>
#include <reent.h>
#include <sched.h>
#include <stdlib.h>
#include <sys/time.h>

#include "sys/os.h"
#include "extra/threads.h"
#include "threads.h"

#define DEFAULT_STACK 0x100000 // (it only uses memory once it's touched)

// ---- Threads ----
// What there is about the first one (and any that thread_create made, without libc)
static struct __pthread first_thread;

// The first thread's libc data is what newlib has already
void __init_threads(void) {
	first_thread.reent = _impure_ptr;
	first_thread.detached = true;
	set_thread_data(&first_thread);
}

pthread_t pthread_self(void) {
	pthread_t self = get_thread_data();
	return self != NULL ? self : &first_thread;
}

int pthread_equal(pthread_t a, pthread_t b) {
	return a == b;
}

// newlib finds this thread's errno and so on with this
struct _reent *__getreent(void) {
	return pthread_self()->reent;
}

static void run_thread(void *thread) {
	pthread_t self = thread;
	pthread_exit(self->start(self->param));
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start)(void *), void *param) {
	pthread_t new = __new_thread(run_thread, NULL, attr != NULL ? (size_t)attr->stacksize : DEFAULT_STACK);
	if (new == NULL)
		return EAGAIN;
	new->param = param;
	new->start = start;
	new->func_param = new;
	new->detached = attr != NULL && attr->detachstate == PTHREAD_CREATE_DETACHED;
	*thread = new; // (it could have ended before this returns)
	if (__start_thread(new).id == CAP_ALL)
		return EAGAIN;
	return 0;
}

void pthread_exit(void *result) {
	pthread_self()->result = result;
	exit_thread();
}

int pthread_join(pthread_t thread, void **result) {
	if (thread == pthread_self())
		return EDEADLK;
	if (thread->detached)
		return EINVAL;
	while (!__atomic_load_n(&thread->finished, __ATOMIC_ACQUIRE))
		yield();
	if (result != NULL)
		*result = thread->result;
	free(thread);
	return 0;
}

int pthread_detach(pthread_t thread) {
	return __detach_thread(thread) ? 0 : EINVAL;
}

int sched_yield(void) {
	yield();
	return 0;
}

// (stdio calls this. Nothing can cancel a thread yet)
int pthread_setcancelstate(int state, int *old) {
	(void)state;
	if (old != NULL)
		*old = PTHREAD_CANCEL_DISABLE;
	return 0;
}

int pthread_attr_init(pthread_attr_t *attr) {
	*attr = (pthread_attr_t){ .is_initialized = 1, .stacksize = DEFAULT_STACK, .detachstate = PTHREAD_CREATE_JOINABLE };
	return 0;
}

int pthread_attr_destroy(pthread_attr_t *attr) {
	attr->is_initialized = 0;
	return 0;
}

int pthread_attr_setstacksize(pthread_attr_t *attr, size_t size) {
	if (size < 4096 || size > 0x7FFFFFFF)
		return EINVAL;
	attr->stacksize = size;
	return 0;
}

int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *size) {
	*size = attr->stacksize;
	return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t *attr, int state) {
	if (state != PTHREAD_CREATE_DETACHED && state != PTHREAD_CREATE_JOINABLE)
		return EINVAL;
	attr->detachstate = state;
	return 0;
}

int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *state) {
	*state = attr->detachstate;
	return 0;
}

// ---- Waiting ----
#define PATIENCE 1000 // how many times to look before it's likely to be long, so that it sleeps

// (looks is how many times it's looked)
static void wait_a_bit(int looks) {
	if (looks < PATIENCE)
		yield();
	else
		thread_sleep(1);
}

static bool is_time(const struct timespec *when) {
	return when->tv_nsec >= 0 && when->tv_nsec < 1000000000;
}

static bool is_past(const struct timespec *when) {
	struct timeval now;
	gettimeofday(&now, NULL);
	return now.tv_sec > when->tv_sec || (now.tv_sec == when->tv_sec && now.tv_usec * 1000 >= when->tv_nsec);
}

// (they're the same one: see clock_gettime)
static bool is_clock(clockid_t clock) {
	return clock == CLOCK_REALTIME || clock == CLOCK_MONOTONIC;
}

// ---- Mutexes ----
// (exit_thread in threads.c unlocks one too. PTHREAD_MUTEX_INITIALIZER is all 0)

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr) {
	*mutex = (pthread_mutex_t){ .type = attr != NULL ? attr->type : PTHREAD_MUTEX_NORMAL };
	return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex) {
	(void)mutex;
	return 0;
}

static bool has_owner(const pthread_mutex_t *mutex) {
	return mutex->type == PTHREAD_MUTEX_RECURSIVE || mutex->type == PTHREAD_MUTEX_ERRORCHECK;
}

// (only its owner can find that it is, whatever the others are doing)
static bool is_mine(pthread_mutex_t *mutex) {
	return __atomic_load_n(&mutex->owner, __ATOMIC_RELAXED) == pthread_self();
}

int pthread_mutex_trylock(pthread_mutex_t *mutex) {
	if (__sync_bool_compare_and_swap(&mutex->locked, 0, 1)) {
		if (has_owner(mutex))
			__atomic_store_n(&mutex->owner, pthread_self(), __ATOMIC_RELAXED);
		return 0;
	}
	if (mutex->type == PTHREAD_MUTEX_RECURSIVE && is_mine(mutex)) {
		mutex->again++;
		return 0;
	}
	return EBUSY;
}

// (until can be NULL)
static int lock_until(pthread_mutex_t *mutex, const struct timespec *until) {
	// Give up our time slice while someone else holds it
	while (pthread_mutex_trylock(mutex) != 0) {
		if (mutex->type == PTHREAD_MUTEX_ERRORCHECK && is_mine(mutex))
			return EDEADLK;
		if (until != NULL && is_past(until))
			return ETIMEDOUT;
		yield();
	}
	return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex) {
	return lock_until(mutex, NULL);
}

int pthread_mutex_timedlock(pthread_mutex_t *mutex, const struct timespec *until) {
	return is_time(until) ? lock_until(mutex, until) : EINVAL;
}

int pthread_mutex_clocklock(pthread_mutex_t *mutex, clockid_t clock, const struct timespec *until) {
	return is_clock(clock) ? pthread_mutex_timedlock(mutex, until) : EINVAL;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex) {
	if (has_owner(mutex)) {
		if (!is_mine(mutex))
			return EPERM;
		if (mutex->again > 0) {
			mutex->again--;
			return 0;
		}
		__atomic_store_n(&mutex->owner, NULL, __ATOMIC_RELAXED);
	}
	__atomic_store_n(&mutex->locked, 0, __ATOMIC_RELEASE);
	return 0;
}

int pthread_mutexattr_init(pthread_mutexattr_t *attr) {
	*attr = (pthread_mutexattr_t){ .is_initialized = 1, .type = PTHREAD_MUTEX_NORMAL };
	return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t *attr) {
	attr->is_initialized = 0;
	return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type) {
	if (type < PTHREAD_MUTEX_NORMAL || type > PTHREAD_MUTEX_DEFAULT)
		return EINVAL;
	attr->type = type;
	return 0;
}

int pthread_mutexattr_gettype(const pthread_mutexattr_t *attr, int *type) {
	*type = attr->type;
	return 0;
}

// ---- Condition variables ----
// Each is a number that a signal changes. (They all wake up then, which signal can do too)

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr) {
	(void)attr;
	*cond = PTHREAD_COND_INITIALIZER;
	return 0;
}

int pthread_cond_destroy(pthread_cond_t *cond) {
	(void)cond;
	return 0;
}

int pthread_cond_broadcast(pthread_cond_t *cond) {
	__atomic_add_fetch(cond, 1, __ATOMIC_RELEASE);
	return 0;
}

int pthread_cond_signal(pthread_cond_t *cond) {
	return pthread_cond_broadcast(cond);
}

// (until can be NULL)
int pthread_cond_timedwait(pthread_cond_t *cond, pthread_mutex_t *mutex, const struct timespec *until) {
	const pthread_cond_t before = __atomic_load_n(cond, __ATOMIC_ACQUIRE); // (what's signalled once the mutex is unlocked changes it)
	int result = pthread_mutex_unlock(mutex);
	if (result != 0)
		return result;
	for (int i = 0; __atomic_load_n(cond, __ATOMIC_ACQUIRE) == before; i++) {
		if (until != NULL && is_past(until)) {
			result = ETIMEDOUT;
			break;
		}
		wait_a_bit(i);
	}
	pthread_mutex_lock(mutex);
	return result;
}

int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex) {
	return pthread_cond_timedwait(cond, mutex, NULL);
}

int pthread_cond_clockwait(pthread_cond_t *cond, pthread_mutex_t *mutex, clockid_t clock, const struct timespec *until) {
	return is_clock(clock) ? pthread_cond_timedwait(cond, mutex, until) : EINVAL;
}

// ---- Read/write locks ----
// Each is how many threads are reading, or this
#define WRITING 0x80000000

int pthread_rwlock_init(pthread_rwlock_t *lock, const pthread_rwlockattr_t *attr) {
	(void)attr;
	*lock = PTHREAD_RWLOCK_INITIALIZER;
	return 0;
}

int pthread_rwlock_destroy(pthread_rwlock_t *lock) {
	(void)lock;
	return 0;
}

int pthread_rwlock_tryrdlock(pthread_rwlock_t *lock) {
	pthread_rwlock_t readers = __atomic_load_n(lock, __ATOMIC_RELAXED);
	do {
		if (readers == WRITING)
			return EBUSY;
	} while (!__atomic_compare_exchange_n(lock, &readers, readers + 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED));
	return 0;
}

int pthread_rwlock_trywrlock(pthread_rwlock_t *lock) {
	pthread_rwlock_t nobody = 0;
	return __atomic_compare_exchange_n(lock, &nobody, WRITING, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED) ? 0 : EBUSY;
}

// (until can be NULL)
static int rwlock_until(pthread_rwlock_t *lock, int (*try)(pthread_rwlock_t *), const struct timespec *until) {
	for (int i = 0; try(lock) != 0; i++) {
		if (until != NULL && is_past(until))
			return ETIMEDOUT;
		wait_a_bit(i);
	}
	return 0;
}

int pthread_rwlock_rdlock(pthread_rwlock_t *lock) {
	return rwlock_until(lock, pthread_rwlock_tryrdlock, NULL);
}

int pthread_rwlock_wrlock(pthread_rwlock_t *lock) {
	return rwlock_until(lock, pthread_rwlock_trywrlock, NULL);
}

int pthread_rwlock_timedrdlock(pthread_rwlock_t *lock, const struct timespec *until) {
	return is_time(until) ? rwlock_until(lock, pthread_rwlock_tryrdlock, until) : EINVAL;
}

int pthread_rwlock_timedwrlock(pthread_rwlock_t *lock, const struct timespec *until) {
	return is_time(until) ? rwlock_until(lock, pthread_rwlock_trywrlock, until) : EINVAL;
}

int pthread_rwlock_clockrdlock(pthread_rwlock_t *lock, clockid_t clock, const struct timespec *until) {
	return is_clock(clock) ? pthread_rwlock_timedrdlock(lock, until) : EINVAL;
}

int pthread_rwlock_clockwrlock(pthread_rwlock_t *lock, clockid_t clock, const struct timespec *until) {
	return is_clock(clock) ? pthread_rwlock_timedwrlock(lock, until) : EINVAL;
}

int pthread_rwlock_unlock(pthread_rwlock_t *lock) {
	if (__atomic_load_n(lock, __ATOMIC_RELAXED) == WRITING)
		__atomic_store_n(lock, 0, __ATOMIC_RELEASE);
	else
		__atomic_sub_fetch(lock, 1, __ATOMIC_RELEASE);
	return 0;
}

// ---- Once ----
#define ONCE_RUNNING 1
#define ONCE_DONE 2

int pthread_once(pthread_once_t *once, void (*init)(void)) {
	if (__sync_bool_compare_and_swap(&once->init_executed, 0, ONCE_RUNNING)) {
		init();
		__atomic_store_n(&once->init_executed, ONCE_DONE, __ATOMIC_RELEASE);
	}
	while (__atomic_load_n(&once->init_executed, __ATOMIC_ACQUIRE) != ONCE_DONE)
		yield(); // (another thread's doing it)
	return 0;
}

// ---- Keys: each thread has a value of its own for each ----
#define KEYS 64
#define DESTRUCTOR_TRIES 4 // (they can set values again)

static struct {
	bool used;
	u32 version; // how many times it's been created: values from before that aren't its
	void (*destructor)(void *);
} keys[KEYS];
static pthread_mutex_t keys_lock = PTHREAD_MUTEX_INITIALIZER;

struct __key_value {
	const void *value;
	u32 version;
};

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *)) {
	int result = EAGAIN;
	pthread_mutex_lock(&keys_lock);
	for (pthread_key_t i = 0; i < KEYS; i++) {
		if (!keys[i].used) {
			keys[i].used = true;
			keys[i].version++;
			keys[i].destructor = destructor;
			*key = i;
			result = 0;
			break;
		}
	}
	pthread_mutex_unlock(&keys_lock);
	return result;
}

int pthread_key_delete(pthread_key_t key) {
	if (key >= KEYS || !keys[key].used)
		return EINVAL;
	pthread_mutex_lock(&keys_lock);
	keys[key].used = false;
	pthread_mutex_unlock(&keys_lock);
	return 0;
}

void *pthread_getspecific(pthread_key_t key) {
	pthread_t self = pthread_self();
	if (key >= KEYS || self->values == NULL || self->values[key].version != keys[key].version)
		return NULL;
	return (void *)self->values[key].value;
}

int pthread_setspecific(pthread_key_t key, const void *value) {
	pthread_t self = pthread_self();
	if (key >= KEYS || !keys[key].used)
		return EINVAL;
	if (self->values == NULL) {
		self->values = calloc(KEYS, sizeof(struct __key_value));
		if (self->values == NULL)
			return ENOMEM;
	}
	self->values[key] = (struct __key_value){ value, keys[key].version };
	return 0;
}

// A thread is ending: destroy its values
void __destroy_values(pthread_t self) {
	bool again = self->values != NULL;
	for (int tries = 0; again && tries < DESTRUCTOR_TRIES; tries++) {
		again = false;
		for (pthread_key_t i = 0; i < KEYS; i++) {
			void *value = pthread_getspecific(i);
			self->values[i].value = NULL;
			if (value != NULL && keys[i].used && keys[i].destructor != NULL) {
				keys[i].destructor(value);
				again = true;
			}
		}
	}
	free(self->values);
	self->values = NULL;
}
