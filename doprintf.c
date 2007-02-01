/*****************************************************************************
doprintf.c: what printf and the rest have in common (svn r965)

%[flag][width][.prec][mod][conv]
flag:	-	left justify, pad right w/ blanks
	0	pad left w/ 0 for numerics
	+	always print sign, + or -
	' '	print a blank where a + would go
	#	0 before octal, 0x before hex

width, prec:	a number, or * for an int argument

mod:	hh, h	char, short
	l	long (32-bit)
	ll, j	long long (64-bit)
	z, t	size_t, ptrdiff_t

conv:	d,i	decimal int
	u	decimal unsigned
	o	octal
	x,X	hex
	c	char
	s	string
	p	pointer
	n	store how many characters there were so far
	f,e,g,a	(and capitals) not printed yet, but taken off the list, so
		that the arguments after it line up
*****************************************************************************/
#include "stdio.h"
#include "string.h"
#include "stdarg.h"
#include "sys/types.h"

#define PR_LJ	0x01	/* left justify */
#define PR_CA	0x02	/* use A-F instead of a-f for hex */
#define PR_LZ	0x04	/* pad left with '0' instead of ' ' */
#define PR_PL	0x08	/* + for positive numbers */
#define PR_SP	0x10	/* ' ' for positive numbers */
#define PR_AL	0x20	/* 0 or 0x prefix */

/* 2^64-1 in base 8 has 22 digits */
#define PR_BUFLEN	24

struct output {
	int (*fn)(unsigned int c, void **helper);
	void *ptr;
	int error;
	int count;
};

static void put(struct output *o, char c)
{
	if (o->error)
		return;
	o->error = o->fn((unsigned char)c, &o->ptr);
	o->count++;
}

static void pad(struct output *o, char c, int n)
{
	for (; n > 0; n--)
		put(o, c);
}

static void put_field(struct output *o, unsigned flags, int width, const char *s, int len)
{
	if (!(flags & PR_LJ))
		pad(o, ' ', width - len);
	for (int i = 0; i < len; i++)
		put(o, s[i]);
	if (flags & PR_LJ)
		pad(o, ' ', width - len);
}

/* prec: at least how many digits, or -1 */
static void put_number(struct output *o, unsigned flags, int width, int prec, unsigned long long num, unsigned radix, const char *prefix)
{
	char buf[PR_BUFLEN];
	char *where = buf + PR_BUFLEN;
	const char *digits = (flags & PR_CA) ? "0123456789ABCDEF" : "0123456789abcdef";

	/* (0 has no digits, unless there must be one) */
	if (num == 0 && prec != 0)
		*--where = '0';
	while (num != 0) {
		*--where = digits[num % radix];
		num /= radix;
	}

	int len = buf + PR_BUFLEN - where;
	int prefix_len = strlen(prefix);
	int zeroes = prec - len;
	if (prec < 0 && (flags & PR_LZ) && !(flags & PR_LJ))
		zeroes = width - prefix_len - len;
	if (zeroes < 0)
		zeroes = 0;
	width -= prefix_len + zeroes + len;

	if (!(flags & PR_LJ))
		pad(o, ' ', width);
	for (int i = 0; i < prefix_len; i++)
		put(o, prefix[i]);
	pad(o, '0', zeroes);
	for (int i = 0; i < len; i++)
		put(o, where[i]);
	if (flags & PR_LJ)
		pad(o, ' ', width);
}

/* Calls fn for each character to be output, with a pointer to a copy of ptr,
 * until it returns something other than 0 (which goes to *error).
 * Returns how many characters there were */
int __do_printf(const char *fmt, va_list args, int (*fn)(unsigned int c, void **helper), void *ptr, int *error)
{
	struct output o = { fn, ptr, 0, 0 };

	for (; *fmt && !o.error; fmt++) {
		unsigned flags = 0;
		int width = 0, prec = -1;
		int size = sizeof(int);

		if (*fmt != '%') {		/* not %... */
			put(&o, *fmt);		/* ...just echo it */
			continue;
		}
		fmt++;

		for (;; fmt++) {
			if (*fmt == '-')
				flags |= PR_LJ;
			else if (*fmt == '0')
				flags |= PR_LZ;
			else if (*fmt == '+')
				flags |= PR_PL;
			else if (*fmt == ' ')
				flags |= PR_SP;
			else if (*fmt == '#')
				flags |= PR_AL;
			else
				break;
		}

		if (*fmt == '*') {
			fmt++;
			width = va_arg(args, int);
			if (width < 0) {
				flags |= PR_LJ;
				width = -width;
			}
		} else {
			while (*fmt >= '0' && *fmt <= '9')
				width = 10 * width + (*fmt++ - '0');
		}
		if (*fmt == '.') {
			fmt++;
			prec = 0;
			if (*fmt == '*') {
				fmt++;
				prec = va_arg(args, int);
			} else {
				while (*fmt >= '0' && *fmt <= '9')
					prec = 10 * prec + (*fmt++ - '0');
			}
		}

		if (*fmt == 'h') {
			fmt++;
			size = sizeof(short);
			if (*fmt == 'h') {
				fmt++;
				size = sizeof(char);
			}
		} else if (*fmt == 'l') {
			fmt++;
			size = sizeof(long);
			if (*fmt == 'l') {
				fmt++;
				size = sizeof(long long);
			}
		} else if (*fmt == 'j') {
			fmt++;
			size = sizeof(long long);
		} else if (*fmt == 'z' || *fmt == 't') {
			fmt++;
			size = sizeof(size_t);
		}

		switch (*fmt) {
		case 'd':
		case 'i': {
			long long num = size == sizeof(long long) ? va_arg(args, long long) : va_arg(args, int);
			if (size == sizeof(short))
				num = (short)num;
			else if (size == sizeof(char))
				num = (signed char)num;
			const char *sign = num < 0 ? "-" : (flags & PR_PL) ? "+" : (flags & PR_SP) ? " " : "";
			put_number(&o, flags, width, prec, num < 0 ? -(unsigned long long)num : (unsigned long long)num, 10, sign);
			break;
		}
		case 'X':
			flags |= PR_CA;
			/* FALL THROUGH */
		case 'x':
		case 'o':
		case 'u': {
			unsigned long long num = size == sizeof(long long) ? va_arg(args, unsigned long long) : va_arg(args, unsigned int);
			if (size == sizeof(short))
				num = (unsigned short)num;
			else if (size == sizeof(char))
				num = (unsigned char)num;
			const char *prefix = "";
			if ((flags & PR_AL) && num != 0 && *fmt != 'u')
				prefix = *fmt == 'o' ? "0" : *fmt == 'x' ? "0x" : "0X";
			put_number(&o, flags, width, prec, num, *fmt == 'u' ? 10 : *fmt == 'o' ? 8 : 16, prefix);
			break;
		}
		case 'p':
			put_number(&o, flags, width, prec, (pointer)va_arg(args, void *), 16, "0x");
			break;
		case 'c': {
			char c = (char)va_arg(args, int);
			put_field(&o, flags, width, &c, 1);
			break;
		}
		case 's': {
			const char *s = va_arg(args, const char *);
			int len = 0;
			if (s == NULL)
				s = "(null)";
			/* (it needn't end, if it's as long as the precision) */
			while ((prec < 0 || len < prec) && s[len] != '\0')
				len++;
			put_field(&o, flags, width, s, len);
			break;
		}
		case 'n':
			*va_arg(args, int *) = o.count;
			break;
		case 'f': case 'F':
		case 'e': case 'E':
		case 'g': case 'G':
		case 'a': case 'A':
			(void)va_arg(args, double);
			break;
		case '%':
			put(&o, '%');
			break;
		case '\0':
			fmt--;	/* the format ends in the middle of this */
			break;
		default:
			break;
		}
	}
	*error = o.error;
	return o.count;
}
