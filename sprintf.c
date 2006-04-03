/* sprintf.c - Text formatting functions
 * Copyright (C) 2005  Henry Harrington
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA. */

#include "stdio.h"
#include "stdarg.h"

struct pf_buffer {
	char *buf;
	size_t size;	/* (without the 0 at the end) */
	size_t offset;
};

static int sprintf_helper(unsigned int c, void **helper)
{
	struct pf_buffer *buf = *(struct pf_buffer **)helper;

	/* What doesn't fit is only counted */
	if (buf->offset < buf->size)
		buf->buf[buf->offset++] = c;
	return 0;
}

int vsnprintf(char *str, size_t size, const char *format, va_list ap)
{
	struct pf_buffer buf = { str, size > 0 ? size - 1 : 0, 0 };
	int error;
	int retval = __do_printf(format, ap, sprintf_helper, &buf, &error);

	if (size > 0)
		str[buf.offset] = '\0';
	return retval;
}

int vsprintf(char *str, const char *format, va_list ap)
{
	return vsnprintf(str, (size_t)-1, format, ap);
}

int snprintf(char *str, size_t size, const char *format, ...)
{
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = vsnprintf(str, size, format, ap);
	va_end(ap);

	return retval;
}

int sprintf(char *str, const char *format, ...)
{
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = vsprintf(str, format, ap);
	va_end(ap);

	return retval;
}
