// POSIX-compatible mutexes. (Attributes aren't supported: pass NULL)

#ifndef user_pthread_h
#define user_pthread_h

#include "sys/types.h"

#ifdef __cplusplus
extern "C" {
#endif

// pthread_mutex_t foo = PTHREAD_MUTEX_INITIALIZER
typedef unsigned int pthread_mutex_t;
#define PTHREAD_MUTEX_INITIALIZER 0

// These return 0, as they can't fail
int pthread_mutex_init(pthread_mutex_t *mutex, const void *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);

#ifdef __cplusplus
};
#endif

#endif
