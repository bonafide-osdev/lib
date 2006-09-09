/* stdio.c: stdio operations not involving files, which are in cfileio.c (the
 * sprintf functions are in sprintf.c) */

#include "stdio.h"
#include "extra/diag.h"
#include "extra/io.h"

int sscanf(const char *s, const char *format, ...)
{
	(void)s;
	(void)format;
	errno = EUNSUPP;
	return EOF;
}

int vsscanf(const char *s, const char *format, va_list arg)
{
	(void)s;
	(void)format;
	(void)arg;
	errno = EUNSUPP;
	return EOF;
}

// The debug port (bochs and qemu print what's written to it). In one
// instruction, so that two programs' lines are less likely to be mixed up
static void debug_write(const char *s, size_t len)
{
	__asm__ volatile("rep outsb" : "+S"(s), "+c"(len) : "d"((u16)0xe9) : "memory");
}

int debug_putchar(int c)
{
	outportb(0xe9, c);
	return (unsigned char)c;
}

int debug_puts(const char *string)
{
	debug_write(string, strlen(string));
	debug_putchar('\n');
	return 0;
}

struct debug_buffer {
	size_t len;
	char data[128];
};

static int debug_helper(unsigned int c, void **helper)
{
	struct debug_buffer *b = *(struct debug_buffer **)helper;
	b->data[b->len++] = c;
	if (b->len == sizeof(b->data)) {
		debug_write(b->data, b->len);
		b->len = 0;
	}
	return 0;
}

/* Only for debugging purpose */
int debug_printf(const char *format, ...)
{
	struct debug_buffer b;
	int retval;
	int error;
	va_list ap;

	b.len = 0;
	va_start(ap, format);
	retval = __do_printf(format, ap, debug_helper, &b, &error);
	va_end(ap);
	debug_write(b.data, b.len);

	return retval;
}
