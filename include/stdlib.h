#ifndef _STDLIB_H
#define _STDLIB_H

#include "types.h"
#include "errno.h"
#include "ctype.h"
#include "stdio.h"
#include "string.h"

#ifdef __cplusplus
extern "C" {
#endif

struct _div_t;
struct _ldiv_t;
struct _lldiv_t;
typedef struct _div_t div_t;
typedef struct _ldiv_t ldiv_t;
typedef struct _lldiv_t lldiv_t;

#if !defined(WCHAR_DEFINED) && !defined(__cplusplus)	// C++ has its own
typedef short wchar_t;
#define WCHAR_DEFINED
#endif

#define _MAX_EXIT_HANDLERS	32
typedef void(*_exithandler)(void);
typedef int(*_searchfunc)(const void *, const void *);

#ifndef NAN
#define NAN	(0.0 / 0.0)
#endif

#ifndef INFINITY
#define INFINITY	(1.0 / 0.0)
#ifndef INF
#define INF INFINITY
#endif
#endif

#ifndef NULL
#define NULL	0
#endif

#define EXIT_FAILURE	-1
#define EXIT_SUCCESS	0

#define RAND_MAX	32767

#define MB_CUR_MAX	(size_t)MB_LEN_MAX

#ifndef HUGE_VAL
#define HUGE_VAL	(__builtin_huge_val())
#endif
#ifndef HUGE_VALF
#define HUGE_VALF	(__builtin_huge_valf())
#endif
#ifndef HUGE_VALL
#define HUGE_VALL	(__builtin_huge_vall())
#endif

double atof(const char *nptr);
int atoi(const char *nptr);
long int atol(const char *nptr);
long long int atoll(const char *nptr);

double strtod(const char *ptr, char **endptr);
float strtof(const char *ptr, char **endptr);
long double strtold(const char *ptr, char **endptr);

long int strtol(const char *ptr, char **endptr, int base);
long long int strtoll(const char *ptr, char **endptr, int base);
unsigned long int strtoul(const char *ptr, char **endptr, int base);
unsigned long long int strtoull(const char *ptr, char **endptr, int base);

int rand(void);
void srand(unsigned int seed);

void *calloc(size_t nmemb, size_t size);
void free(void *ptr);
void *malloc(size_t size);
void *realloc(void *ptr, size_t size);
void *memalign(size_t alignment, size_t size);

void abort(void) __attribute__((noreturn));
int atexit(void(*func)(void));
void exit(int status) __attribute__((noreturn));
void _Exit(int status) __attribute__((noreturn));

char *getenv(const char *name);

int system(const char *string);

void *bsearch(const void *key, const void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *));
void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *));

int abs(int j);
long int labs(long int j);
long long int llabs(long long int j);

div_t div(int numer, int denom);
ldiv_t ldiv(long int numer, long int denom);
lldiv_t lldiv(long long int numer, long long int denom);

int mblen(const char *s, size_t n);
int mbtowc(wchar_t *pwc, const char *s, size_t n);
int wctomb(char *s, wchar_t wc);
size_t mbstowcs(wchar_t *pwc, const char *s, size_t n);
size_t wcstombs(char *s, const wchar_t *pws, size_t n);

#ifdef __cplusplus
};
#endif

#endif	/* _STDLIB_H	*/
