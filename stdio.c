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
#include "thing/libthing.h"
#include "console/console.h"
#include "vfs/vfs.h"
#include "diag.h"
#include "io.h"
#include "locks.h"
#include "os.h"

// Streams are libthing things (svn r696): stdin, stdout and stderr are the
// process's console (libconsole), and fopen's files come from the VFS
// (libvfs). A stream whose thing can seek and knows its size is buffered: the
// buffer holds the file's bytes from buffer_pos, and is written back if it
// was changed. Others go straight to their thing.
struct _FILE
{
	thing *thing;
	u8 mode;	// __FMODE_*
	int buffermode;	// _IOFBF, _IOLBF (taken as full) or _IONBF

	u8 *buffer;
	u8 ownbuffer;	// whether setvbuf allocated buffer (so it's freed)
	size_t buffersize;
	fpos_t buffer_pos;	// where in the thing buffer starts
	size_t bufferlen;	// how much of buffer is the thing's
	u8 dirty;	// buffer was written to: fflush writes it back

	fpos_t pos;	// the stream's position
	u32 err;
	u8 eof;
	int push_back;	// EOF, or ungetc's character

	struct _FILE *prev, *next;	// the streams open, for the end
};

FILE *stdin;
FILE *stdout;
FILE *stderr;

static FILE *open_streams;
static lock streams_lock = initial_lock;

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

static inline bool is_buffered(FILE *stream)
{
	return stream->buffermode != _IONBF && stream->buffer != NULL;
}

// Writes a changed buffer back to the thing
static int flush_buffer(FILE *stream)
{
	if (!is_buffered(stream) || !stream->dirty)
	{
		return 0;
	}
	if (!thing_seek(stream->thing, stream->buffer_pos) ||
		thing_write(stream->thing, stream->buffer, stream->bufferlen) < stream->bufferlen)
	{
		stream->err = 1;
		return EOF;
	}
	stream->dirty = 0;
	return 0;
}

// Reads the thing's bytes from the stream's position into the buffer
// (flushed first)
static void fill_buffer(FILE *stream)
{
	stream->buffer_pos = stream->pos;
	stream->bufferlen = 0;
	if (thing_seek(stream->thing, stream->pos))
	{
		stream->bufferlen = thing_read(stream->thing, stream->buffer, stream->buffersize);
		if (stream->bufferlen > stream->buffersize)
		{
			stream->bufferlen = 0;	// (a read that failed)
		}
	}
}

static void free_buffer(FILE *stream)
{
	if (stream->ownbuffer)
	{
		free(stream->buffer);
	}
	stream->buffer = NULL;
	stream->ownbuffer = 0;
	stream->buffersize = 0;
	stream->bufferlen = 0;
	stream->dirty = 0;
	stream->buffermode = _IONBF;
}

// Sets stream up for t, which it then owns, and adds it to the streams open
static FILE *open_thing(FILE *stream, thing *t, const char *mode)
{
	if (!stream || !t)
	{
		if (t)
		{
			thing_close(t);
		}
		return NULL;
	}

	memset(stream, 0, sizeof(*stream));
	stream->thing = t;
	stream->mode = __stdio_get_fmode(mode);
	stream->buffermode = _IONBF;
	stream->push_back = EOF;

	// Now try to buffer it: things that can't be stay unbuffered
	setvbuf(stream, NULL, _IOFBF, BUFSIZ);

	grab_lock(&streams_lock);
	stream->next = open_streams;
	if (open_streams)
	{
		open_streams->prev = stream;
	}
	open_streams = stream;
	release_lock(&streams_lock);
	return stream;
}

// Flushes and closes stream's thing, and takes it off the streams open; the
// FILE itself stays
static int close_stream(FILE *stream)
{
	int result = fflush(stream);

	grab_lock(&streams_lock);
	if (stream->prev)
	{
		stream->prev->next = stream->next;
	}
	else
	{
		open_streams = stream->next;
	}
	if (stream->next)
	{
		stream->next->prev = stream->prev;
	}
	release_lock(&streams_lock);

	free_buffer(stream);
	thing_close(stream->thing);
	stream->thing = NULL;
	return result;
}

void __stdio_startup(void)
{
	thing *t = console_to_thing(NULL);

	// Three things, so closing one stream leaves the others working
	stdin = open_thing((FILE *)malloc(sizeof(FILE)), t, "r");
	stdout = open_thing((FILE *)malloc(sizeof(FILE)), t ? thing_duplicate(t) : NULL, "w");
	stderr = open_thing((FILE *)malloc(sizeof(FILE)), t ? thing_duplicate(t) : NULL, "w");
}

void __stdio_shutdown(void)
{
	while (open_streams)
	{
		fclose(open_streams);
	}
	stdin = stdout = stderr = NULL;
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
	int result = close_stream(stream);
	free(stream);
	return result;
}

int fflush(FILE *stream)
{
	if (!stream)
	{
		// All of them
		int result = 0;
		grab_lock(&streams_lock);
		for (FILE *s = open_streams; s; s = s->next)
		{
			if (flush_buffer(s) == EOF)
			{
				result = EOF;
			}
		}
		release_lock(&streams_lock);
		return result;
	}
	stream->push_back = EOF;
	return flush_buffer(stream);
}

// Opens filename from the VFS into stream
static FILE *open_file(FILE *stream, const char *filename, const char *mode)
{
	// (3: read and write, as crash opens files; the VFS can't make files yet)
	vfs_object *vo = vfs_open(filename, (mimetype_t){0, 0}, 3);
	thing *t = vfs_to_thing(vo);

	if (vo && !t)
	{
		vfs_close(vo);
		free(vo);
	}
	return open_thing(stream, t, mode);
}

FILE *fopen(const char *filename, const char *mode)
{
	FILE *stream = (FILE *)malloc(sizeof(FILE));
	if (!stream)
	{
		return NULL;
	}

	FILE *result = open_file(stream, filename, mode);
	if (!result)
	{
		free(stream);
	}
	return result;
}

FILE *freopen(const char *filename, const char *mode, FILE *stream)
{
	if (!stream)
	{
		// A new stream (svn r697)
		return filename ? fopen(filename, mode) : NULL;
	}
	if (!filename)
	{
		stream->mode = __stdio_get_fmode(mode);
		return stream;
	}

	close_stream(stream);
	FILE *result = open_file(stream, filename, mode);
	if (!result)
	{
		free(stream);
	}
	return result;
}

int setvbuf(FILE *stream, char *buf, int mode, size_t size)
{
	if (!stream)
	{
		return 1;
	}
	if (flush_buffer(stream) == EOF)
	{
		return 1;
	}
	if (mode == _IONBF)
	{
		free_buffer(stream);
		return 0;
	}
	if (size == 0 || !thing_buffered(stream->thing) || thing_size(stream->thing) == (size_t)-1)
	{
		return 1;	// (it stays as it was)
	}

	u8 *buffer = (u8 *)buf;
	if (!buffer)
	{
		buffer = (u8 *)malloc(size);
		if (!buffer)
		{
			return 1;
		}
	}
	free_buffer(stream);
	stream->buffer = buffer;
	stream->ownbuffer = buf == NULL;
	stream->buffersize = size;
	stream->buffermode = mode;
	stream->buffer_pos = stream->pos;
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

int printf(const char *format, ...)
{
	int result = 0;
	va_list ap;
	va_start(ap, format);
	result = vfprintf(stdout, format, ap);
	va_end(ap);
	return result;
}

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
	unsigned char c;

	if (!stream)
	{
		return EOF;
	}
	if (stream->push_back != EOF)
	{
		c = (unsigned char)stream->push_back;
		stream->push_back = EOF;
		stream->pos++;
		return c;
	}
	if (stream->eof)
	{
		return EOF;
	}
	if (!(stream->mode & __FMODE_R))
	{
		stream->err = 1;
		return EOF;
	}

	if (!is_buffered(stream))
	{
		if (thing_read(stream->thing, &c, 1) == 1)
		{
			stream->pos++;
			return c;
		}
		stream->eof = 1;
		return EOF;
	}

	if (stream->pos < stream->buffer_pos ||
		stream->pos - stream->buffer_pos >= stream->bufferlen)
	{
		// Not in the buffer: read in the part of the file it's in
		if (flush_buffer(stream) == EOF)
		{
			return EOF;
		}
		fill_buffer(stream);
		if (stream->bufferlen == 0)
		{
			stream->eof = 1;
			return EOF;
		}
	}
	return stream->buffer[stream->pos++ - stream->buffer_pos];
}

char *fgets(char *s, int n, FILE *stream)
{
	int i = 0;
	int c;

	if (n <= 0)
	{
		return NULL;
	}
	while (i < n - 1)
	{
		c = fgetc(stream);
		if (c == EOF)
		{
			if (i == 0)
			{
				return NULL;
			}
			break;
		}
		if (c == '\n' || c == '\r' || c == '\f')
		{
			break;
		}
		s[i++] = (char)c;
	}
	s[i] = '\0';
	return s;
}

int fputc(int c, FILE *stream)
{
	unsigned char ch = (unsigned char)c;

	if (!stream)
	{
		return EOF;
	}
	if (!(stream->mode & __FMODE_W))
	{
		stream->err = 1;
		return EOF;
	}

	if (!is_buffered(stream))
	{
		if (thing_write(stream->thing, &ch, 1) == 1)
		{
			stream->pos++;
			return ch;
		}
		stream->err = 1;
		return EOF;
	}

	if (stream->pos < stream->buffer_pos ||
		stream->pos - stream->buffer_pos >= stream->buffersize ||
		stream->pos - stream->buffer_pos > stream->bufferlen)
	{
		// Not in (or just after) the buffer: read in the part it's in, so
		// writing it back keeps what's around it
		if (flush_buffer(stream) == EOF)
		{
			return EOF;
		}
		fill_buffer(stream);
	}
	size_t at = (size_t)(stream->pos - stream->buffer_pos);
	stream->buffer[at] = ch;
	if (at + 1 > stream->bufferlen)
	{
		stream->bufferlen = at + 1;
	}
	stream->dirty = 1;
	stream->pos++;
	return ch;
}

int fputs(const char *s, FILE *stream)
{
	size_t len = strlen(s);
	if (fwrite(s, 1, len, stream) < len)
	{
		return EOF;
	}
	return (int)len;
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
	int c;
	while (1)
	{
		c = fgetc(stdin);
		if (c == EOF || c == '\n' || c == '\r' || c == '\f')
		{
			s[i] = '\0';
			break;
		}
		s[i++] = (char)c;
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
	if (c == EOF || !stream || stream->push_back != EOF)
	{
		return EOF;
	}
	stream->push_back = (unsigned char)c;
	stream->pos--;
	stream->eof = 0;
	return (unsigned char)c;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	unsigned char *p = (unsigned char*)ptr;
	int c;
	size_t i, j;

	for (i = 0; i < nmemb; i++)
	{
		for (j = 0; j < size; j++)
		{
			c = fgetc(stream);
			if (c == EOF)
			{
				return i;
			}
			*p++ = (unsigned char)c;
		}
	}
	return i;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	const unsigned char *p = (const unsigned char*)ptr;
	size_t i, j;

	if (!stream || size == 0 || nmemb == 0)
	{
		return 0;
	}
	if (!is_buffered(stream))
	{
		// In one go: a printf to the console is one message
		if (!(stream->mode & __FMODE_W))
		{
			stream->err = 1;
			return 0;
		}
		size_t written = thing_write(stream->thing, ptr, size * nmemb);
		if (written > size * nmemb)
		{
			written = 0;	// (a write that failed)
		}
		if (written < size * nmemb)
		{
			stream->err = 1;
		}
		stream->pos += written;
		return written / size;
	}

	for (i = 0; i < nmemb; i++)
	{
		for (j = 0; j < size; j++)
		{
			if (fputc(*p++, stream) == EOF)
			{
				return i;
			}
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
	s64 base;

	if (!stream)
	{
		errno = EBADF;
		return 1;
	}
	if (whence == SEEK_SET)
	{
		base = 0;
	}
	else if (whence == SEEK_CUR)
	{
		base = (s64)stream->pos;
	}
	else if (whence == SEEK_END)
	{
		size_t size = thing_size(stream->thing);
		if (size == (size_t)-1)
		{
			errno = EUNSUPP;
			return 1;
		}
		base = (s64)size;	// (svn added whence rather than offset)
	}
	else
	{
		errno = EINVAL;
		return 1;
	}
	if (base + offset < 0)
	{
		errno = EINVAL;
		return 1;
	}

	if (fflush(stream) == EOF)
	{
		return 1;
	}
	// Buffered streams seek as they next read or write; others now
	if (!is_buffered(stream) && !thing_seek(stream->thing, (off_t)(base + offset)))
	{
		errno = EUNSUPP;
		return 1;
	}
	stream->pos = (fpos_t)(base + offset);
	stream->eof = 0;
	return 0;
}

int fsetpos(FILE *stream, const fpos_t *pos)
{
	return fseek(stream, (long int)*pos, SEEK_SET);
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
	if (stream)
	{
		stream->err = 0;
	}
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
	fprintf(stderr, "%s: %s\n", s, strerror(errno));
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
