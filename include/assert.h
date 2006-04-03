#ifndef _ASSERT_H
#define _ASSERT_H

#ifdef __cplusplus
extern "C" {
#endif

void __assert_failed(const char *file, const char *function, unsigned int line, const char *str) __attribute__((noreturn));

#ifdef __cplusplus
};
#endif

// assert(b) - in debug mode, ends the thread with a message if b is false
#ifndef NDEBUG
#define assert(cond) do { \
	if (!(cond)) \
		__assert_failed(__FILE__, __FUNCTION__, __LINE__, #cond); \
} while (0)
#else
#define assert(cond) ((void)0)
#endif

#endif /* _ASSERT_H */
