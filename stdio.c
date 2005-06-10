/* stdio.c: stdio operations not involving files (svn r731 moved the
 * streams to libcfileio) */

#define __STDIO_FLAG_LEFT_JUSTIFY	0x01
#define __STDIO_FLAG_SIGNED			0x02
#define __STDIO_FLAG_SPACED			0x04
#define __STDIO_FLAG_ALTERNATE		0x08
#define __STDIO_FLAG_ZEROPAD		0x10

#define __STDIO_LENGTH_CHAR			0x01
#define __STDIO_LENGTH_SHORT		0x02
#define __STDIO_LENGTH_LONG			0x04
#define __STDIO_LENGTH_LONGLONG		0x08
#define __STDIO_LENGTH_INTMAX		0x10
#define __STDIO_LENGTH_SIZE			0x20
#define __STDIO_LENGTH_PTRDIFF		0x40
#define __STDIO_LENGTH_LONGDOUBLE	0x80

#include "stdio.h"
#include "diag.h"
#include "io.h"
#include "os.h"

int snprintf(char *s, size_t n, const char *format, ...)
{
	int len;
	va_list ap;
	va_start(ap, format);
	len = vsnprintf(s, n, format, ap);
	va_end(ap);
	return len;
}

int sprintf(char *s, const char *format, ...)
{
	int i;
	va_list ap;
	va_start(ap, format);
	i = vsprintf(s, format, ap);
	va_end(ap);
	return i;
}

int sscanf(const char *s, const char *format, ...)
{
	(void)s;
	(void)format;
	errno = EUNSUPP;
	return EOF;
}

int vsnprintf(char *s, size_t n, const char *format, va_list arg)
{
	char *temp = (char*)malloc(1024 * 1024);
	size_t len, i;
	if (temp == NULL)
		return -1;
	vsprintf(temp, format, arg);
	len = strlen(temp);
	if (n > 0)
	{
		// Copy what fits, always terminated
		for (i = 0; i < len && i < n - 1; i++)
			s[i] = temp[i];
		s[i] = '\0';
	}
	free(temp);
	return (int)len;
}

static int __stdio_get_converter(const char *s, int *flags, int *width, int *precision, int *length, char *converter)
{
	int i;
	int j;
	char temp[16];

	for (i = 0; i < (int)strlen(s); i++)
	{
		if (s[i] == '-')
		{
			*flags |= __STDIO_FLAG_LEFT_JUSTIFY;
		}
		else if (s[i] == '+')
		{
			*flags |= __STDIO_FLAG_SIGNED;
		}
		else if (s[i] == ' ')
		{
			*flags |= __STDIO_FLAG_SPACED;
		}
		else if (s[i] == '#')
		{
			*flags |= __STDIO_FLAG_ALTERNATE;
		}
		else if (s[i] == '0')
		{
			*flags |= __STDIO_FLAG_ZEROPAD;
		}
		else
		{
			break;
		}
	}

	j = i;
	for (; i < (int)strlen(s); i++)
	{
		if (!isdigit(s[i]) || i - j >= (int)sizeof(temp) - 1)
		{
			break;
		}
		temp[i - j] = s[i];
	}
	temp[i - j] = '\0';
	(void)temp; // the width isn't read from it yet

	if (s[i] == '*')
	{
		*width = INT_MAX;
	}
	else
	{
		*width = atoi(temp);
	}

	if (s[i] == '.')
	{
		i++;
		j = i;
		for (; i < (int)strlen(s); i++)
		{
			if (!isdigit(s[i]))
			{
				break;
			}
			temp[i - j] = s[i];
		}
		temp[i - j] = '\0';

		if (s[i] == '*')
		{
			*precision = INT_MAX;
		}
		else
		{
			*precision = atoi(temp);
		}
	}

	for (; i < (int)strlen(s); i++)
	{
		if (s[i] == 'h')
		{
			if (s[i + 1] == 'h')
			{
				*length |= __STDIO_LENGTH_CHAR;
				i++;
			}
			else
			{
				*length |= __STDIO_LENGTH_SHORT;
			}
		}
		else if (s[i] == 'l')
		{
			if (s[i + 1] == 'l')
			{
				*length |= __STDIO_LENGTH_LONG;
				i++;
			}
			else
			{
				*length |= __STDIO_LENGTH_LONGLONG;
			}
		}
		else if (s[i] == 'j')
		{
			*length |= __STDIO_LENGTH_INTMAX;
		}
		else if (s[i] == 'z')
		{
			*length |= __STDIO_LENGTH_SIZE;
		}
		else if (s[i] == 't')
		{
			*length |= __STDIO_LENGTH_PTRDIFF;
		}
		else if (s[i] == 'L')
		{
			*length |= __STDIO_LENGTH_LONGDOUBLE;
		}
		else
		{
			break;
		}
	}

	*converter = s[i];
	converter[1] = '\0';

	return i;
}

static char __stdio_get_ascii(char c)
{
	char v = '0' + c;
	if (v > '9')
	{
		v += 7;
	}
	return v;
}

static void __attribute__((unused)) __stdio_i2xa(int val, char *hex)
{
	int idx = 0;
	int idx2 = 0;
	while (val > 0)
	{
		idx2 = val % 16;
		val -= 16;
		hex[idx] = __stdio_get_ascii(idx2 + 1);
		idx++;
	}
	hex[idx + 1] = '\0';
}

static int __stdio_printn(char *s, int i, unsigned int n, int radix)
{
	unsigned int div;
	div = (unsigned int)n / radix;
	if (div)
	{
		i = __stdio_printn(s, i, div, radix);
	}
	s[i] = __stdio_get_ascii(n % radix);
	i++;
	return i;
}

static void __stdio_convert_length(int length, int *iArg, double *fArg)
{
	if (length & __STDIO_LENGTH_CHAR)
	{
		*iArg = (char)*iArg;
	}
	else if (length & __STDIO_LENGTH_SHORT)
	{
		*iArg = (short)*iArg;
	}
	else if (length & __STDIO_LENGTH_LONG)
	{
		*iArg = (long)*iArg;
	}
	else if (length & __STDIO_LENGTH_LONGLONG)
	{
		*iArg = (long long)*iArg;
	}
	else if (length & __STDIO_LENGTH_INTMAX)
	{
		// intmax_t not defined. Do nothing.
		//*iArg = (intmax_t)*iArg;
	}
	else if (length & __STDIO_LENGTH_SIZE)
	{
		*iArg = (size_t)*iArg;
	}
	else if (length & __STDIO_LENGTH_PTRDIFF)
	{
		*iArg = (ptrdiff_t)*iArg;
	}
	else if (length & __STDIO_LENGTH_LONGDOUBLE)
	{
		*fArg = (long double)*fArg;
	}
}

static int __stdio_make_int(int flags, char *sign, unsigned int iArg, char *temp, int radix, char respectsign)
{
	int l;
	if (iArg > (UINT_MAX / 2) && respectsign)
	{
		temp[0] = '-';
		l = 1;
		*sign = 1;
		l = __stdio_printn(temp, l, ~iArg + 1, radix);
	}
	else
	{
		if (flags & __STDIO_FLAG_SIGNED)
		{
			temp[0] = '+';
			l = 1;
			*sign = 1;
			l = __stdio_printn(temp, l, iArg, radix);
		}
		else
		{
			l = 0;
			*sign = 0;
			l = __stdio_printn(temp, l, iArg, radix);
		}
	}
	temp[l] = '\0';
	return l;
}

static void __stdio_get_intpart(char sign, const char *temp, char *temp2)
{
	int l;
	int m;
	l = sign;
	for (m = l; m < (int)strlen(temp) + 1; m++)
	{
		temp2[m - l] = temp[m];
	}
}

static void __stdio_do_precision(int precision, char sign, char *temp, const char *temp2)
{
	int m;
	int l = sign;
	if (!precision)
	{
		precision = strlen(temp2);
	}
	if (precision)
	{
		m = precision;
		while (m > (int)strlen(temp2))
		{
			temp[l] = '0';
			m--;
			l++;
		}
		for (m = 0; m < (int)strlen(temp2); m++)
		{
			temp[l] = temp2[m];
			l++;
		}
	}
}

static int __stdio_do_width(int flags, int width, int j, char *s, const char *temp)
{
	int m;
	if (flags & __STDIO_FLAG_LEFT_JUSTIFY)
	{
		for (m = 0; m < (int)strlen(temp); m++)
		{
			s[j] = temp[m];
			j++;
		}
		while (m < width)
		{
			if (flags & __STDIO_FLAG_ZEROPAD)
			{
				s[j] = '0';
			}
			else
			{
				s[j] = ' ';
			}
			j++;
			m++;
		}
	}
	else
	{
		m = width;
		if (m)
		{
			while (m - strlen(temp) > 0)
			{
				if (flags & __STDIO_FLAG_ZEROPAD)
				{
					s[j] = '0';
				}
				else
				{
					s[j] = ' ';
				}
				j++;
				m--;
			}
		}
		for (m = 0; m < (int)strlen(temp); m++)
		{
			s[j] = temp[m];
			j++;
		}
	}
	return j;
}

/* our little workhorse. This function is the only one that actually carries out the processing */
int vsprintf(char *s, const char *format, va_list arg)
{
	int i = 0;
	int j = 0;
	int l = 0;

	int flags;
	int width;
	int precision;
	int length;
	char converter[8];
	char sign;

	char temp[1024];
	char temp2[1024];
	char *sArg;
	int iArg;
	unsigned int uArg;
	double fArg;
	void *pArg;

	for (i = 0; i < (int)strlen(format); i++)
	{
		if (format[i] != '%')
		{
			s[j] = format[i];
			j++;
		}
		else
		{
			flags = 0;
			width = 0;
			precision = 0;
			length = 0;
			converter[0] = '\0';
			i += __stdio_get_converter(&format[i + 1], &flags, &width, &precision, &length, converter) + 1;

			switch (converter[0])
			{
				case 'd':
				case 'i':
				{
					iArg = va_arg(arg, int);
					l = 0;
					__stdio_convert_length(length, &iArg, &fArg);
					l = __stdio_make_int(flags, &sign, iArg, temp, 10, true);

					__stdio_get_intpart(sign, temp, temp2);
					__stdio_do_precision(precision, sign, temp, temp2);

					j = __stdio_do_width(flags, width, j, s, temp);

					break;
				}
				case 'o':
				{
					iArg = va_arg(arg, int);
					l = 0;
					__stdio_convert_length(length, &iArg, &fArg);
					l = __stdio_make_int(flags, &sign, iArg, temp, 8, false);

					__stdio_get_intpart(sign, temp, temp2);
					__stdio_do_precision(precision, sign, temp, temp2);

					j = __stdio_do_width(flags, width, j, s, temp);

					break;
				}
				case 'u':
				{
					uArg = va_arg(arg, unsigned int);
					l = 0;
					__stdio_convert_length(length, (int *)&uArg, &fArg);
					l = __stdio_make_int(flags, &sign, uArg, temp, 10, false);

					__stdio_get_intpart(sign, temp, temp2);
					__stdio_do_precision(precision, sign, temp, temp2);

					j = __stdio_do_width(flags, width, j, s, temp);

					break;
				}
				case 'x':
				{
					uArg = va_arg(arg, unsigned int);
					l = 0;
					__stdio_convert_length(length, (int *)&uArg, &fArg);
					l = __stdio_make_int(flags, &sign, uArg, temp, 16, false);

					__stdio_get_intpart(sign, temp, temp2);
					__stdio_do_precision(precision, sign, temp, temp2);

					for (l = 0; l < (int)strlen(temp); l++)
					{
						if (temp[l] >= 'A' && temp[l] <= 'F')
						{
							temp[l] += 'a' - 'A';
						}
					}

					j = __stdio_do_width(flags, width, j, s, temp);

					break;
				}
				case 'X':
				{
					uArg = va_arg(arg, unsigned int);
					l = 0;
					__stdio_convert_length(length, (int *)&uArg, &fArg);
					l = __stdio_make_int(flags, &sign, uArg, temp, 16, false);

					__stdio_get_intpart(sign, temp, temp2);
					__stdio_do_precision(precision, sign, temp, temp2);

					j = __stdio_do_width(flags, width, j, s, temp);
					break;
				}
				case 'f':
				case 'F':
				case 'e':
				case 'E':
				case 'g':
				case 'G':
				case 'a':
				case 'A':
				{
					// not printed yet, but taken off the list so the
					// arguments after it line up
					fArg = va_arg(arg, double);
					(void)fArg;
					break;
				}
				case 'c':
				{
					iArg = va_arg(arg, int);
					s[j] = (unsigned char)iArg;
					j++;
					break;
				}
				case 's':
				{
					sArg = va_arg(arg, char*);
					l = 0;
					while (*sArg)
					{
						s[j] = *sArg;
						sArg++;
						j++;
						l++;
						if (precision > 0 && l >= precision)	// precision defaults to 0, which means print the whole string
						{
							break;
						}
					}
					break;
				}
				case 'p':
				{
					// the pointer's value, in hex
					pArg = va_arg(arg, void*);
					__stdio_make_int(0, &sign, (unsigned int)pArg, temp, 16, false);
					s[j++] = '0';
					s[j++] = 'x';
					for (l = 0; temp[l]; l++)
					{
						s[j++] = (temp[l] >= 'A' && temp[l] <= 'F') ? temp[l] + 'a' - 'A' : temp[l];
					}
					break;
				}
				case 'n':
				{
					pArg = va_arg(arg, void*);
					*((int*)pArg) = j;
					break;
				}
				case '%':
				{
					s[j] = '%';
					j++;
					break;
				}
			}
		}
	}
	s[j] = '\0';
	return j;
}

int vsscanf(const char *s, const char *format, va_list arg)
{
	(void)s;
	(void)format;
	(void)arg;
	errno = EUNSUPP;
	return EOF;
}

// The port is claimed on first use: most modules never print here (svn r696
// moved these from print.c, which went to libconsole)
int e9_print(const char *string){
	static bool grabbed = false;
	if(!grabbed){
		grab_ioports(0xe9, 1);
		grabbed = true;
	}
	while(*string) {
		outportb(0xe9,*string);
		string++;
	}
	return 0;
}

/* Only for debugging purpose */
void printf_bochs (const char *format, ...) {

	char *buf = malloc(1024);
	if (buf == NULL) return;

	va_list args;
	va_start(args, format);
	vsnprintf(buf, 1024, format , args);
	e9_print(buf);
	va_end(args);
	free(buf);
}
