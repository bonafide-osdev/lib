/* stdio.c: definitions for stdio funcs */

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
#include "console.h"
#include "diag.h"	// print
#include "os.h"

struct _FILE
{
	fpos_t pos;
	u8 *buffer;
	u32 bufferptr;
	u32 buffersize;
	u32 bufferlen;
	u8 buffermode;
	u8 ownbuffer;	// whether setvbuf allocated buffer (so fclose frees it)
	u8 mode;
	u32 err;
	u8 eof;
	u8 push_back;
};

FILE *__desc;
int __ndesc = 3;

FILE *stdin;
FILE *stdout;
FILE *stderr;

static u8 __stdio_get_fmode(const char *mode)
{
	u8 ret = 0;
	size_t i;

	for (i = 0; mode[i] != '\0'; i++)
	{
		if (mode[i] == 'r')
		{
			ret |= __FMODE_R;
		}
		else if (mode[i] == 'w')
		{
			ret |= __FMODE_W;
		}
		else if (mode[i] == 'b')
		{
			ret |= __FMODE_B;
		}
		else if (mode[i] == '+')
		{
			ret |= __FMODE_R;
			ret |= __FMODE_W;
		}
		else if (mode[i] == 'a')
		{
			ret |= __FMODE_A;
		}
	}

	return ret;
}

// stdout and stderr go to the process's console, through print.c, each
// call's text whole (so text from one printf isn't split up)
extern console default_console;

static int __stdio_console_write(const char *s)
{
	// print sends one message, so longer text goes in pieces (on the heap:
	// stacks are small)
	const size_t most = CONSOLE_MESSAGE_MAX - sizeof(console_print_t) - 1;
	size_t length = strlen(s);
	size_t done = 0;
	char *piece;

	if (default_console.id == NO_CONSOLE && !set_default_console(NULL))
	{
		errno = EUNSUPP;
		return EOF;	// no console
	}
	if (length <= most)
	{
		print(&default_console, s);
		return (int)length;
	}

	piece = (char *)malloc(most + 1);
	if (!piece)
	{
		return EOF;
	}
	while (done < length)
	{
		size_t n = length - done;
		if (n > most)
		{
			n = most;
		}
		memcpy(piece, s + done, n);
		piece[n] = '\0';
		print(&default_console, piece);
		done += n;
	}
	free(piece);
	return (int)length;
}

static int __stdio_is_console(FILE *stream)
{
	return stream != NULL && (stream == stdout || stream == stderr);
}

// stdin reads keys from the keyboard driver
static thread_num __stdio_keyb = { INVALID_PID, INVALID_TID };

static int __stdio_read_key(void)
{
	char c;

	while (__stdio_keyb.pid == INVALID_PID)
	{
		__stdio_keyb = find_ipc_name("keyb");
		if (__stdio_keyb.pid == INVALID_PID)
		{
			i_give_up();
		}
	}
	send_ipc(__stdio_keyb, 0, NULL, 0, NULL, 0);
	receive_ipc_from(__stdio_keyb, NULL, &c, 1, NULL, 0);
	return (unsigned char)c;
}

void __stdio_startup(void)
{
	int i;
	__desc = (FILE*)malloc(sizeof(FILE) * FOPEN_MAX);
	memset(__desc, 0, sizeof(FILE) * FOPEN_MAX);	// no eof, error or buffer yet
	for (i = 0; i < FOPEN_MAX; i++)
	{
		__desc[i].buffermode = 0;
	}
	stdin = &__desc[0];
	stdout = &__desc[1];
	stderr = &__desc[2];
}

void __stdio_shutdown(void)
{
	free(__desc);
}

int remove(const char *filename)
{
	(void)filename;
	errno = EUNSUPP;
	return 1;
}

int rename(const char *old, const char *newname)
{
	(void)newname;
	(void)old;
	errno = EUNSUPP;
	return 1;
}

FILE *tmpfile(void)
{
	FILE *stream;
	stream = fopen(tmpnam(NULL), "wb+");
	return stream;
}

char *tmpnam(char *s)
{
	thread_num threadid;
	static char buffer[L_tmpnam];
	char temp[L_tmpnam];
	int i = 0;

	threadid = (thread_num){ 0, 0 };//who_am_i();
	for (i = 0; i < TMP_MAX; i++)
	{
		sprintf(temp, "tmp%.3i%.10i", i, threadid.pid);
	}
	if (i == TMP_MAX)
	{
		return NULL;
	}
	if (!s)
	{
		strcpy(buffer, temp);
		return buffer;
	}
	else
	{
		strcpy(s, temp);
		return s;
	}
}

int fclose(FILE *stream)
{
	if (!stream)
	{
		return EOF;
	}
	if (stream->ownbuffer)
	{
		free(stream->buffer);
	}
	stream->buffer = NULL;
	stream->ownbuffer = 0;
	stream->buffersize = 0;
	stream->buffermode = 0;
	stream->bufferptr = 0;
	stream->bufferlen = 0;
	stream->pos = 0;
	return 0;
}

int fflush(FILE *stream)
{
	if (stream && stream->buffer)
	{
		if (fwrite(stream->buffer, 1, stream->bufferlen, stream) < stream->bufferlen)
		{
			stream->err = 1;
			return EOF;
		}
	}
	return 0;
}

FILE *fopen(const char *filename, const char *mode)
{
	(void)filename;	// not opened yet: the stream is only a buffer
	(void)mode;
	if (__ndesc >= FOPEN_MAX)
	{
		return NULL;
	}
	FILE *stream = &__desc[__ndesc++];
	stream->pos = 0;
	stream->ownbuffer = 0;
	setvbuf(stream, NULL, _IOFBF, BUFSIZ);
	stream->bufferptr = 0;
	stream->buffersize = BUFSIZ;
	stream->bufferlen = 0;
	stream->err = 0;
	stream->eof = 0;
	stream->mode = __stdio_get_fmode(mode);
	// TODO: do work of creating file if necessary, positioning pos according to mode, etc
	errno = EUNSUPP;
	return NULL;
	//return stream;
}

FILE *freopen(const char *filename, const char *mode, FILE *stream)
{
	if (!filename)
	{
		stream->mode = __stdio_get_fmode(mode);
	}
	else
	{
		fclose(stream);
		stream = fopen(filename, mode);
	}
	return stream;
}

int setvbuf(FILE *stream, char *buf, int mode, size_t size)
{
	if (!stream)
	{
		return 1;
	}
	if (stream->ownbuffer)
	{
		free(stream->buffer);
	}
	if (buf)
	{
		stream->buffer = (u8 *)buf;
		stream->ownbuffer = 0;
	}
	else
	{
		stream->buffer = (u8*)malloc(sizeof(u8) * size);
		stream->ownbuffer = 1;
	}
	stream->buffersize = size;
	stream->buffermode = mode;
	return 0;
}

void setbuf(FILE *stream, char *buf)
{
	if (buf)
	{
		setvbuf(stream, buf, _IOFBF, BUFSIZ);
	}
	else
	{
		setvbuf(stream, buf, _IONBF, BUFSIZ);
	}
}

int fprintf(FILE *stream, const char *format, ...)
{
	int value = 0;
	va_list ap;
	va_start(ap, format);
	value = vfprintf(stream, format, ap);
	va_end(ap);
	return value;
}

int fscanf(FILE *stream, const char *format, ...)
{
	(void)stream;
	(void)format;
	errno = EUNSUPP;
	return EOF;
}
/*
int printf(const char *format, ...)
{
	int result = 0;
	va_list ap;
	va_start(ap, format);
	result = vfprintf(stdout, format, ap);
	va_end(ap);
	return result;
}
*/
int scanf(const char *format, ...)
{
	int result = 0;
	va_list ap;
	va_start(ap, format);
	result = vfscanf(stdin, format, ap);
	va_end(ap);
	return result;
}

int snprintf(char *s, size_t n, const char *format, ...)
{
	char *temp = (char*)malloc(1024 * 1024);
	int i;
	va_list ap;
	va_start(ap, format);
	vsprintf(temp, format, ap);
	for (i = 0; (size_t)i < n && i < (int)strlen(temp); i++)
	{
		s[i] = temp[i];
	}
	s[n - 1] = '\0';
	va_end(ap);
	free(temp);
	return i;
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

int vfprintf(FILE *stream, const char *format, va_list arg)
{
	int result = 0;
	int value = 0;
	char *temp = (char*)malloc(1024 * 1024);
	value = vsprintf(temp, format, arg);
	result = fputs(temp, stream);
	if (result == EOF)
	{
		value = -1;
	}
	free(temp);
	return value;
}

int vfscanf(FILE *stream, const char *format, va_list arg)
{
	(void)arg;
	(void)stream;
	(void)format;
	errno = EUNSUPP;
	return EOF;
}

int vprintf(const char *format, va_list arg)
{
	int value = 0;
	int result = 0;
	char *temp = (char*)malloc(1024 * 1024);
	value = vsprintf(temp, format, arg);
	result = printf("%s", temp);
	if (result == -1)
	{
		value = -1;
	}
	free(temp);
	return value;
}

int vscanf(const char *format, va_list arg)
{
	(void)arg;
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

int fgetc(FILE *stream)
{
	if (!stream || stream->eof)
	{
		return EOF;
	}
	if (stream == stdin)
	{
		return __stdio_read_key();
	}
	// There is nothing to read from yet (fread reads through here)
	errno = EUNSUPP;
	return EOF;
}

char *fgets(char *s, int n, FILE *stream)
{
	int i = 0;
	while (1)
	{
		if (i > n -1)
		{
			s[i] = '\0';
			break;
		}
		s[i] = fgetc(stream);
		if (s[i] == '\n' || s[i] == '\r' || s[i] == '\f' || s[i] == EOF)
		{
			if (i == 0 && s[i] == EOF)
			{
				s = NULL;
				break;
			}
			s[i] = '\0';
			break;
		}
		i++;
	}
	return s;
}

int fputc(int c, FILE *stream)
{
	if (__stdio_is_console(stream))
	{
		char s[2] = { (char)c, '\0' };
		return __stdio_console_write(s) == EOF ? EOF : (unsigned char)c;
	}
	// There is nothing to write to yet (fwrite writes through here)
	errno = EUNSUPP;
	return EOF;
}

int fputs(const char *s, FILE *stream)
{
	char c;
	int i = 0;
	if (__stdio_is_console(stream))
	{
		return __stdio_console_write(s);
	}
	while (s[i] != '\0')
	{
		c = s[i];
		if (fputc(c, stream) == EOF)
		{
			return EOF;
		}
		i++;
	}
	return i;
}

int getc(FILE *stream)
{
	return fgetc(stream);
}

int getchar(void)
{
	return fgetc(stdin);
}

char *gets(char *s)
{
	int i = 0;
	char c;
	while (1)
	{
		c = fgetc(stdin);
		s[i] = c;
		if (c == EOF || c == '\n' || c == '\r' || c == '\f')
		{
			s[i] = '\0';
			break;
		}
		i++;
	}
	return s;
}

int putc(int c, FILE *stream)
{
	return fputc(c, stream);
}

int putchar(int c)
{
	return fputc(c, stdout);
}

int puts(const char *s)
{
	// C's puts writes to stdout, and ends the line
	if (fputs(s, stdout) == EOF || fputc('\n', stdout) == EOF)
	{
		return EOF;
	}
	return 1;
}

int ungetc(int c, FILE *stream)
{
	if (c == EOF)
	{
		return EOF;
	}
	stream->push_back = (unsigned char)c;
	stream->eof = 0;
	return (unsigned char)c;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	unsigned char *p = (unsigned char*)ptr;
	int c;
	size_t i = 0;
	size_t j = 0;
	size_t k = 0;
	for (i = 0; i < nmemb; i++)
	{
		for (j = 0; j < size; j++)
		{
			c = fgetc(stream);
			if (c == EOF)
			{
				return i;	// only whole items count
			}
			p[k] = (unsigned char)c;
			k++;
		}
	}
	return i;
}

size_t fwrite(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	unsigned char *p = (unsigned char*)ptr;
	size_t i = 0;
	size_t j = 0;
	size_t k = 0;
	for (i = 0; i < nmemb; i++)
	{
		for (j = 0; j < size; j++)
		{
			if (fputc((unsigned char)p[k], stream) == EOF)
			{
				return i;	// only whole items count
			}
			k++;
		}
	}
	return i;
}

int fgetpos(FILE *stream, fpos_t *pos)
{
	if (!stream)
	{
		errno = EBADF;
		return 1;
	}
	*pos = stream->pos;
	return 0;
}

int fseek(FILE *stream, long int offset, int whence)
{
	if (whence == SEEK_CUR)
	{
		stream->pos += offset;
	}
	else if (whence == SEEK_END)
	{
		// get the file length from the vfs
		// stream->pos = vfs_get_file_length(...)
		//stream->pos += offset;
		errno = EUNSUPP;
		return 1;
	}
	else if (whence == SEEK_SET)
	{
		stream->pos = offset;
	}
	stream->eof = 0;
	stream->bufferptr = 16;
	return 0;
}

int fsetpos(FILE *stream, const fpos_t *pos)
{
	if (!stream)
	{
		errno = EBADF;
		return 1;
	}
	stream->pos = *pos;
	stream->eof = 0;
	stream->bufferptr = 16;
	return 0;
}

long int ftell(FILE *stream)
{
	if (!stream)
	{
		errno = EBADF;
		return -1L;
	}
	return (long int)stream->pos;
}

void rewind(FILE *stream)
{
	fseek(stream, 0L, SEEK_SET);
}

void clearerr(FILE *stream)
{
	stream->eof = 0;
	stream->err = 0;
}

int feof(FILE *stream)
{
	return stream->eof;
}

int ferror(FILE *stream)
{
	return stream->err;
}

void perror(const char *s)
{
	fprintf(stderr, "%s: %s", s, strerror(errno));
}

void __stdio_cleanup_handles(void)
{
	int i;
	for (i = 0; i < FOPEN_MAX; i++)
	{
		if (__desc[i].buffermode)	// buffermode == 0 only if the handle is open
		{
			fflush(&__desc[i]);
			fclose(&__desc[i]);
		}
	}
}
