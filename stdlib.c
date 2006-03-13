#include "stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

#define __STDLIB_STRTOLD_STATE_INITIAL	0
#define __STDLIB_STRTOLD_STATE_SUBJECT	1

#define __STDLIB_STRTOLL_STATE_INITIAL	0
#define __STDLIB_STRTOLL_STATE_SUBJECT	1

struct _div_t
{
	int quot;
	int rem;
};

struct _ldiv_t
{
	long int quot;
	long int rem;
};

struct _lldiv_t
{
	long long int quot;
	long long int rem;
};

static _exithandler __stdlib_exithandler[_MAX_EXIT_HANDLERS];
static unsigned char __stdlib_exithandlercount = 0;

// Runs the atexit handlers, last first, as the program ends (a destructor, so
// returning from main runs them too: svn r696)
static void do_atexit(void) __attribute__((destructor));
static void do_atexit(void) {
	int i;
	for (i = __stdlib_exithandlercount - 1; i > -1; i--)
	{
		__stdlib_exithandler[i]();
	}
}

static unsigned char __stdlib_valid_float_char(char c)
{
	return (c == '-' || c == '+' || c == '.' || c == 'x' || c == 'X' || isdigit(c) || c == 'e' || c == 'E');
}

static unsigned char __stdlib_valid_int_char(char c)
{
	return (c == '-' || c == '+' || isalnum(c));
}

static unsigned char __stdlib_isnan(const char *ptr)
{
	char str[16];
	strncpy(str, ptr, sizeof(str) - 1);
	str[sizeof(str) - 1] = '\0';
	if (strcmp(strlwr(str), "nan"))
	{
		return 0;
	}
	return 1;
}

static unsigned char __stdlib_isinf(const char *ptr)
{
	char str[16];
	strncpy(str, ptr, sizeof(str) - 1);
	str[sizeof(str) - 1] = '\0';
	if (strcmp(strlwr(str), "inf") && strcmp(strlwr(str), "infinity"))
	{
		return 0;
	}
	return 1;
}

static double __stdlib_expd(unsigned char base, int pos)
{
	double result = 1.0;
	int i;

	for (i = 0; i < abs(pos); i++)
	{
		if (pos > 0)
		{
			result *= base;
		}
		else
		{
			result /= base;
		}
	}

	return result;
}

// The integer power, for parsing integers without the FPU
static long long __stdlib_expl(unsigned char base, int pos)
{
	if( pos < 0 )
		return 0;
	if( pos == 0 )
		return 1;

	long long result = 1;

	for( int i = 0 ; i < pos ; i++ )
	{
		result *= base;
	}

	return result;
}

static int __stdlib_ctoi(char c)
{
	int result = 0;

	if (isdigit(c))
	{
		result = c - '0';
	}
	else if (isalpha(c))
	{
		result = toupper(c) - 'A' + 10;
	}

	return result;
}

static int __stdlib_strtold(const char *nptr, long double *val, char **endptr)
{
	int errnum = 0;
	int state = __STDLIB_STRTOLD_STATE_INITIAL;
	char subject[1024];
	int i = 0;
	int j = 0;
	unsigned char sign = 0;
	unsigned char base = 10;
	int exponent = 0;
	int unitpos = 0;	// marks the unit place index
	int exppos = 0;		// marks the exponent place index
	unsigned char expsign = 0;

	subject[0] = '\0';
	for (i = 0; nptr[i] != '\0' && j < (int)sizeof(subject) - 1; i++)
	{
		if (state == __STDLIB_STRTOLD_STATE_INITIAL)
		{
			if (!isspace(nptr[i]))
			{
				state = __STDLIB_STRTOLD_STATE_SUBJECT;
				if (__stdlib_isnan(&nptr[i]))
				{
					*val = NAN;
					return errnum;
				}
				else if (__stdlib_isinf(&nptr[i]))
				{
					*val = INFINITY;
					return errnum;
				}
			}
		}
		if (state == __STDLIB_STRTOLD_STATE_SUBJECT)
		{
			if (!__stdlib_valid_float_char(nptr[i]))
			{
				subject[j] = '\0';
				j++;
				break;
			}
			if (tolower(nptr[i]) == 'e')
			{
				exppos = j;
			}
			else if (isdigit(nptr[i]))
			{
				subject[j] = nptr[i];
				j++;
			}
			else if (nptr[i] == '-')
			{
				if (j == 0)
				{
					sign = 1;
				}
				else
				{
					expsign = 1;
				}
			}
			else if (tolower(nptr[i]) == 'x')
			{
				base = 16;
			}
			else if (nptr[i] == '.')
			{
				unitpos = j - 1;
			}
		}
	}
	if (endptr)
	{
		*endptr = (char *)&nptr[i];
	}
	if (j == 0 || subject[j - 1] != '\0')
	{
		// the string ended without a character that stops the number:
		// terminate and count it as the loop's stopping case does
		subject[j] = '\0';
		j++;
	}
	if (!exppos)	// no exponent specified
	{
		exppos = j - 1;
	}
	*val = 0.0;
	if (strcmp(subject, ""))
	{
		for (i = 0; i < exppos; i++)
		{
			*val += __stdlib_expd(base, unitpos - i) * (subject[i] - '0');
		}
		for (i = exppos; i < j - 1; i++)
		{
			exponent += (int)__stdlib_expd(base, (j - 2) - i) * (subject[i] - '0');
		}
		if (exponent)
		{
			if (!expsign)
			{
				*val *= __stdlib_expd(base, exponent);
			}
			else
			{
				*val *= __stdlib_expd(base, -exponent);
			}
		}
	}
	else
	{
		if (endptr)
		{
			*endptr = (char *)nptr;
		}
	}

	if (sign)
	{
		*val = -*val;
	}

	return errnum;
}

static int __stdlib_strtoll(const char *nptr, long long int *val, unsigned char base, char **endptr)
{
	char subject[1024];
	int errnum = 0;
	int i = 0;
	int j = 0;
	unsigned char sign = 0;
	unsigned char state = __STDLIB_STRTOLL_STATE_INITIAL;

	subject[0] = '\0';
	for (i = 0; nptr[i] != '\0' && j < (int)sizeof(subject) - 1; i++)
	{
		if (state == __STDLIB_STRTOLL_STATE_INITIAL)
		{
			if (!isspace(nptr[i]))
			{
				state = __STDLIB_STRTOLL_STATE_SUBJECT;
			}
		}
		if (state == __STDLIB_STRTOLL_STATE_SUBJECT)
		{
			if (!__stdlib_valid_int_char(nptr[i]))
			{
				break;
			}
			if (tolower(nptr[i]) == '-' && j == 0)
			{
				sign = 1;
			}
			else if (tolower(nptr[i]) == 'x')
			{
				base = 16;
			}
			else if (isdigit(nptr[i]) && tolower(nptr[i + 1]) != 'x')
			{
				subject[j] = nptr[i];
				j++;
			}
		}
	}

	if (endptr)
	{
		*endptr = (char *)&nptr[i];
	}
	subject[j] = '\0';
	*val = 0;
	if (strcmp(subject, ""))
	{
		for (i = 0; i < j; i++)
		{
			*val += __stdlib_expl(base, (j - 1) - i) * __stdlib_ctoi(subject[i]);
		}
	}
	else
	{
		if (endptr)
		{
			*endptr = (char *)nptr;
		}
	}
	
	if (sign)
	{
		*val = -*val;
	}

	return errnum;
}

double atof(const char *nptr)
{
	long double ret;

	__stdlib_strtold(nptr, &ret, NULL);
	return (double)ret;
}

int atoi(const char *nptr)
{
	long long int ret;

	__stdlib_strtoll(nptr, &ret, 10, (char**)NULL);
	return (int)ret;
}

long int atol(const char *nptr)
{
	long long int ret;

	__stdlib_strtoll(nptr, &ret, 10, (char**)NULL);
	return (long int)ret;
}

long long int atoll(const char *nptr)
{
	long long int ret;

	__stdlib_strtoll(nptr, &ret, 10, (char**)NULL);
	return ret;
}

double strtod(const char *nptr, char **endptr)
{
	long double ret;
	int err;

	err = __stdlib_strtold(nptr, &ret, endptr);
	if (err)
	{
		errno = err;
	}

	return (double)ret;
}

float strtof(const char *nptr, char **endptr)
{
	long double ret;
	int err;

	err = __stdlib_strtold(nptr, &ret, endptr);
	if (err)
	{
		errno = err;
	}

	return (float)ret;
}

long double strtold(const char *nptr, char **endptr)
{
	long double ret;
	int err;

	err = __stdlib_strtold(nptr, &ret, endptr);
	if (err)
	{
		errno = err;
	}
	
	return ret;
}

long int strtol(const char *nptr, char **endptr, int base)
{
	long long int ret;
	int err;

	err = __stdlib_strtoll(nptr, &ret, base, endptr);
	if (err)
	{
		errno = err;
	}

	return (long int)ret;
}

long long int strtoll(const char *nptr, char **endptr, int base)
{
	long long int ret;
	int err;

	err = __stdlib_strtoll(nptr, &ret, base, endptr);
	if (err)
	{
		errno = err;
	}

	return ret;
}

unsigned long int strtoul(const char *nptr, char **endptr, int base)
{
	long long int ret;
	int err;

	err = __stdlib_strtoll(nptr, &ret, base, endptr);
	if (err)
	{
		errno = err;
	}

	return (unsigned long int)ret;
}

unsigned long long int strtoull(const char *nptr, char **endptr, int base)
{
	long long int ret;
	int err;

	err = __stdlib_strtoll(nptr, &ret, base, endptr);
	if (err)
	{
		errno = err;
	}

	return (unsigned long long int)ret;
}

static unsigned long int __rand_next = 1;

int rand()
{
	__rand_next = __rand_next * 1103515245 + 12345;
	return (unsigned int)(__rand_next / ((RAND_MAX + 1) * 2)) % (RAND_MAX + 1);
}

void srand(unsigned int seed)
{
	__rand_next = seed;
}

#include "malloc.h"

void abort(void)
{
	_Exit(EXIT_FAILURE);
//	raise(SIGABRT);
}

int atexit(_exithandler func)
{
	if (__stdlib_exithandlercount >= _MAX_EXIT_HANDLERS)
	{
		return _MAX_EXIT_HANDLERS;
	}
	__stdlib_exithandler[__stdlib_exithandlercount++] = func;
	return 0;
}

/* XXX TODO XXX
 * fix these so that they actually end the process. Waiting for nick to supply functions to exit threads w/ status
 */

// cstart.c: runs the destructors and shuts stdio down
void __BFOS_fini(void);

void exit(int status)
{
	__BFOS_fini();	// destructors (and so atexit's handlers), then stdio
	_Exit(status);
}

void _Exit(int status)
{
	(void)status;	// (no atexit handlers or flushing: svn's ran them)
	// (the kernel can't end a process yet, only a thread)
	thread_destroy_self();
	while (1) ; // (and it doesn't end those yet)
}

char *getenv(const char *name)
{
	(void)name;
	errno = EUNSUPP;
	return NULL;
}

int system(const char *string)
{
	(void)string;
	errno = EUNSUPP;
	return 0;
}

void *bsearch(const void *key, const void *base, size_t nmemb, size_t size, _searchfunc func)
{
	void *match = NULL;
	size_t j;

	for (j = 0; j < nmemb; j++)
	{
		if (!memcmp(base, key, size))
		{
			match = (void*)base;
			break;
		}
		base = (const char *)base + size;
	}

	func(key, match);

	return match;
}

void qsort(void *base, size_t nmemb, size_t size, _searchfunc func)
{
	void *ptr = base;
	void *temp = malloc(size);
	int result;
	int i;

	for (i = 0; i < (int)nmemb; i++, ptr = (char *)ptr + size)
	{
		if (ptr == base)
		{
			continue;
		}
		result = func(ptr, base);
		if (result < 0)
		{
			memcpy(temp, base, size);
			memcpy(base, ptr, size);
			memcpy(ptr, temp, size);
			i = -1;
			ptr = (char *)base - size;
			continue;
		}
		else if (result > 0)
		{
			continue;
		}
	}
	free(temp);
}

int abs(int j)
{
	if (j < 0)
	{
		return -j;
	}
	return j;
}

long int labs(long int j)
{
	if (j < 0)
	{
		return -j;
	}
	return j;
}

long long int llabs(long long int j)
{
	if (j < 0)
	{
		return -j;
	}
	return j;
}

div_t div(int numer, int denom)
{
	div_t result;
	result.quot = numer / denom;
	result.rem = numer % denom;
	return result;
}

ldiv_t ldiv(long int numer, long int denom)
{
	ldiv_t result;
	result.quot = numer / denom;
	result.rem = numer % denom;
	return result;
}

lldiv_t lldiv(long long int numer, long long int denom)
{
	lldiv_t result;
	result.quot = numer / denom;
	result.rem = numer % denom;
	return result;
}


/* XXX TODO XXX
 * I have no idea what these are actually supposed to do. I just cobbled something together
 * that seemed to make sense. They probably don't work. Fix it yourself if it bothers you.
 */

int mblen(const char *s, size_t n)
{
	if (!s)
	{
		return 0;
	}
	if (n <= MB_LEN_MAX)
	{
		return n;
	}
	return -1;
}

int mbtowc(wchar_t *pwc, const char *s, size_t n)
{
	if (!s)
	{
		return 0;
	}
	if (n <= MB_LEN_MAX)
	{
		memcpy(pwc, s, n);
		return n;
	}
	return -1;
}

int wctomb(char *s, wchar_t wc)
{
	if (!s)
	{
		return -1;
	}
	memcpy(s, &wc, 2);
	return sizeof(wchar_t);
}

size_t wcstombs(char *s, const wchar_t *pwcs, size_t n)
{
	char temp[MB_LEN_MAX];
	int i = 0;
	int j = 0;
	int k = 0;

	while (1)
	{
		j = wctomb(temp, pwcs[i]);
		if (j == -1)
		{
			return (size_t)(-1);
		}
		k += j;
		if ((size_t)k > n)
		{
			break;
		}
		memcpy(&s[i * sizeof(wchar_t)], temp, sizeof(wchar_t));
		i++;
	}
	return k;
}

size_t mbstowcs(wchar_t *pwcs, const char *s, size_t n)
{
	int i = 0;
	int j = 0;
	int k = 0;
	while (1)
	{
		j = mbtowc(&pwcs[i * sizeof(wchar_t)], s, 2);
		if (j == -1)
		{
			return (size_t)(-1);
		}
		k += j;
		if ((size_t)k > n)
		{
			break;
		}
		i++;
	}
	return k;
}

#ifdef __cplusplus
};
#endif
