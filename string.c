#include "string.h"
#include "errno.h"
#include "stdarg.h"

// memcpy, memchr, strcpy, strncpy, memset and memsetw are from Linux's
// include/asm-i386/string.h (svn r668): "NO Copyright (C) 1991, 1992 Linus
// Torvalds, consider these trivial functions to be PD." Each asm that reads
// memory says so ("memory": svn's memchr didn't).

void * memcpy(void * to, const void * from, size_t n)
{
int d0, d1, d2;
__asm__ __volatile__(
	"rep ; movsl\n\t"
	"movl %4,%%ecx\n\t"
	"andl $3,%%ecx\n\t"
	"jz 1f\n\t"	/* pay 2 bytes for a chance to skip microcoded rep */
	"rep ; movsb\n\t"
	"1:"
	: "=&c" (d0), "=&D" (d1), "=&S" (d2)
	: "0" (n/4), "g" (n), "1" ((long) to), "2" ((long) from)
	: "memory");
return (to);
}

void * memmove(void *dest, const void *src, size_t size)
{
    size_t i;

    if ((u8 *)dest <= (const u8 *)src)
        return memcpy(dest, src, size);

    // Overlapping with dest after src: copy backwards
    for (i = size; i > 0; i--)
        ((u8 *)dest)[i - 1] = ((const u8 *)src)[i - 1];

    return dest;
}

void * memchr(const void * cs,int c,size_t count)
{
int d0;
void * res;
if (!count)
	return NULL;
__asm__ __volatile__(
	"repne\n\t"
	"scasb\n\t"
	"je 1f\n\t"
	"movl $1,%0\n"
	"1:\tdecl %0"
	:"=D" (res), "=&c" (d0) : "a" (c),"0" (cs),"1" (count) : "memory");
return res;
}

char * strcpy(char * dest,const char *src)
{
int d0, d1, d2;
if (!dest || !src)
	return dest;
__asm__ __volatile__(
	"1:\tlodsb\n\t"
	"stosb\n\t"
	"testb %%al,%%al\n\t"
	"jne 1b"
	: "=&S" (d0), "=&D" (d1), "=&a" (d2)
	:"0" (src),"1" (dest) : "memory");
return dest;
}

// (as C's: at most count characters, the rest of them zeroed; nothing is
// written past count, so a source as long as count isn't terminated)
char * strncpy(char * dest,const char *src,size_t count)
{
int d0, d1, d2, d3;
if (!dest || !src)
	return dest;
__asm__ __volatile__(
	"1:\tdecl %2\n\t"
	"js 2f\n\t"
	"lodsb\n\t"
	"stosb\n\t"
	"testb %%al,%%al\n\t"
	"jne 1b\n\t"
	"rep\n\t"
	"stosb\n"
	"2:"
	: "=&S" (d0), "=&D" (d1), "=&c" (d2), "=&a" (d3)
	:"0" (src),"1" (dest),"2" (count) : "memory");
return dest;
}

int memcmp(const void *s, const void *t, size_t count)
{
    if (count != 0)
    {
        const unsigned char *p1 = s, *p2 = t;
        do
        {
            if (*p1++ != *p2++)
                return (*--p1 - *--p2);
        } while (--count != 0);
    }
    return (0);
}

int strcmp(const char *s, const char *t)
{
	int i;
	if (!s || !t)
	{
		return 0;
	}
	i = 0;
	while(s[i] == t[i] && t[i] != '\0' && s[i] != '\0') { i++; }
	if(s[i] != '\0' || t[i] != '\0'){
		return s[i] - t[i];
	}
	return (0);
}

// Compares, ignoring case
int strcasecmp(const char *s, const char *t)
{
	int i;
	if (!s || !t)
	{
		return 0;
	}
	i = 0;
	while(toupper((unsigned char)s[i]) == toupper((unsigned char)t[i]) && t[i] != '\0' && s[i] != '\0') { i++; }
	if(s[i] != '\0' || t[i] != '\0'){
		return toupper((unsigned char)s[i]) - toupper((unsigned char)t[i]);
	}
	return (0);
}

// Compares at most count characters (as unsigned chars)
int strncmp(const char *cs, const char *ct, size_t count)
{
	if (!cs || !ct)
	{
		return 0;
	}
	for (; count > 0; count--, cs++, ct++)
	{
		if (*cs != *ct)
			return (unsigned char)*cs < (unsigned char)*ct ? -1 : 1;
		if (*cs == '\0')
			break;
	}
	return 0;
}

static inline void * __memset(void * s, unsigned long c, size_t count)
{
int d0, d1;
__asm__ __volatile__(
	"rep ; stosl\n\t"
	"testb $2,%b3\n\t"
	"je 1f\n\t"
	"stosw\n"
	"1:\ttestb $1,%b3\n\t"
	"je 2f\n\t"
	"stosb\n"
	"2:"
	: "=&c" (d0), "=&D" (d1)
	:"a" (c), "q" (count), "0" (count/4), "1" ((long) s)
	:"memory");
return (s);	
}

void * memset(void * s, int c, size_t count) {
	return __memset(s, 0x01010101UL*(unsigned char)c, count);
}

void * memsetw(void *dest, int val, size_t size) {
	return __memset(dest, 0x00010001UL*(u16)val, size * 2);
}

size_t strlen(const char *str){
	size_t retval;

	if (!str)
	{
		return 0;
	}

	for(retval = 0; *str != '\0';str++)retval++;
	return retval;
}

static int __attribute__((unused)) l2str(unsigned char *dest, unsigned long num,unsigned short base) {
	unsigned char j=0, i,r;
	unsigned long temp;
	unsigned char tmp;

	if(base > 16){
		base = 16;
	}
	if(num >= (unsigned long)base){
		do {
			temp = (num%base);
			if(temp < 10){
				dest[j++] = '0' + temp; //Get the ascii code of the digit
			}else{
				dest[j++] = 'A' + (temp-10); // Get the ascii code of the letter
			}
			num = num / base;
		} while(num);
		r = j;
		dest[j--]='\0'; //Null terminate the string

		// But now dest is reversed so reverse it
		for(i=0; i<=j; --j,i++) {
			tmp = dest[i];
			dest[i] = dest[j];
			dest[j] = tmp;
		}
	}else{
		r = 1;
		if(num < 10){
			dest[j++] = '0' + num; //Get the ascii code of the digit
		}else{
			dest[j++] = 'A' + (num-10); // Get the ascii code of the letter
		}
	}
	return r;
}

/*int vsprintf(char *result,const char *frmt,va_list args){
	int i=0,o=0,i2=0,arg_count=0,v;
	char *c;
	while(frmt[i] != '\0'){
		if(frmt[i] != '%'){
			result[o] = frmt[i];
			i++;o++;
		}else{
			if(frmt[i+1] == 'i' || frmt[i+1] == 'd'){
				v = va_arg(args,int);
				if (v < 0) {
					result[o++] = '-';
					v = -v;
				}
				i2 = l2str((unsigned char *)&result[o],v,10);
				o += i2;
				i += 2;
			}else if(frmt[i+1] == 'x'){
				v = va_arg(args,int);
				i2 = l2str((unsigned char *)&result[o],v,16);
				o += i2;
				i += 2;
			}else if(frmt[i+1] == 'c'){
				result[o] = va_arg(args, int);
				o++;
				i += 2;
			}else if(frmt[i+1] == 's'){
				i2 = 0;
				c = va_arg(args,char *);
				while(c[i2] != '\0'){
					result[o] = c[i2];
					o++; i2++;
				}
				i += 2;
			}else{
				result[o] = frmt[i];
				i++;o++;
			}
		}
	}
	result[o] = '\0';
	return o;
}

int sprintf(char * result, const char * format, ...) {

	int res;

	va_list args;
	va_start(args,format);
	res = vsprintf(result, format, args);
	va_end(args);
	return res;
}*/

char * strcat (char *restrict to, const char *restrict from) {
	if (!to || !from)
	{
		return to;
	}
	strcpy (to + strlen (to), from);
	return to;
}

char *strerror(int errnum)
{
	if (errnum >= 0 && errnum < ENUMERRS)
	{
		return (char *)__errstr[errnum];
	}
	return (char *)"Unknown Error";
}

char *strlwr(char *s)
{
	size_t i;
	for (i = 0; s[i] != '\0'; i++)
	{
		s[i] = tolower((unsigned char)s[i]);
	}
	return s;
}

char *strupr(char *s)
{
	size_t i;
	for (i = 0; s[i] != '\0'; i++)
	{
		s[i] = toupper((unsigned char)s[i]);
	}
	return s;
}

// Whether c is one of set's characters
static bool in_set(char c, const char *set)
{
	for (; *set != '\0'; set++)
		if (*set == c)
			return true;
	return false;
}

// How many characters s starts with that are in accept
size_t strspn(const char *s, const char *accept)
{
	size_t n = 0;
	while (s[n] != '\0' && in_set(s[n], accept))
		n++;
	return n;
}

// How many characters s starts with that aren't in reject
size_t strcspn(const char *s, const char *reject)
{
	size_t n = 0;
	while (s[n] != '\0' && !in_set(s[n], reject))
		n++;
	return n;
}

char *strncat(char *dest, const char *src, size_t n)
{
	char *s = dest;
	/* loop to the NULL in dest */
	while(*s) s++;
	
	while(*src && n) {
		n--;
		*s++ = *src++;
	}
	*s = 0;
	return dest;
}

// The first character of s that is in accept (NULL if none is)
char *strpbrk(const char *s, const char *accept)
{
	s += strcspn(s, accept);
	return *s != '\0' ? (char *)s : NULL;
}

// The first c in s (the terminator counts), or NULL
char *strchr(const char *s, int c)
{
	for (;; s++)
	{
		if (*s == (char)c)
			return (char *)s;
		if (*s == '\0')
			return NULL;
	}
}

// The last c in s (the terminator counts), or NULL
char *strrchr(const char *s, int c)
{
	const char *last = NULL;
	for (;; s++)
	{
		if (*s == (char)c)
			last = s;
		if (*s == '\0')
			return (char *)last;
	}
}

// The first place find occurs in s (s when find is empty, NULL when it doesn't occur)
char *strstr(const char *s, const char *find)
{
	// BSD-licence code from ps2mf (TeX)
	char c, sc;
	size_t len;

	if (!s || !find)
	{
		return NULL;
	}
	if ((c = *find++) != 0)
	{
		len = strlen(find);
		do
		{
			do
			{
				if ((sc = *s++) == 0) return (NULL);
			}
			while (sc != c);
		}
		while (strncmp(s, find, len) != 0);
		s--;
	}
	return ((char *)s);
}
