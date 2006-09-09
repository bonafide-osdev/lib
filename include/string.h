#ifndef user_strings_h
#define user_strings_h

#include "os/types.h"
#include "ctype.h"
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#define restrict
#endif

// (from is overwritten by memmove if they overlap; memcpy's mustn't overlap)
void *memcpy(void *restrict to, const void *restrict from, size_t count);
void *memmove(void *to, const void *from, size_t count);
// copies the lowest byte of ch to the array at to, count times
void *memset(void *to, int ch, size_t count);
// less than 0 if buf1 < buf2, 0 if they're the same, more than 0 if buf1 > buf2
int memcmp(const void *buf1, const void *buf2, size_t count);
// where ch is first in the buffer, or NULL
void *memchr(const void *buffer, int ch, size_t count);

size_t strlen(const char *str);
// (these two's strings mustn't overlap)
char *strcpy(char *restrict to, const char *restrict from);
char *strcat(char *restrict to, const char *restrict from);
// the same, for count characters at most
char *strncpy(char *restrict to, const char *restrict from, size_t count);
char *strncat(char *restrict to, const char *restrict from, size_t count);
// as memcmp
int strcmp(const char *str1, const char *str2);
int strncmp(const char *str1, const char *str2, size_t count);
// strcmp in the order the locale has
int strcoll(const char *str1, const char *str2);
// makes a string that strcmp orders as strcoll does the original. Returns its
// length, which can be more than there was room for
size_t strxfrm(char *restrict str1, const char *restrict str2, size_t count);
// the first and the last ch in str, or NULL
char *strchr(const char *str, int ch);
char *strrchr(const char *str, int ch);
// how much of str1's start is only characters in str2, and only ones that aren't
size_t strspn(const char *str1, const char *str2);
size_t strcspn(const char *str1, const char *str2);
// the first character in str1 that's also in str2, or NULL
char *strpbrk(const char *str1, const char *str2);
// where str2 is first in str1, or NULL
char *strstr(const char *str1, const char *str2);
// str's next part, separated by characters in sep (see string.c)
char *strtok(char *restrict str, const char *restrict sep);
char *strerror(int errnum);

// These aren't in the standard (all but strdup are in extra.c)
char *strdup(const char *str);
int strcasecmp(const char *str1, const char *str2);
char *strlwr(char *s);
char *strupr(char *s);
// size 16-bit values
void *memsetw(void *dest, int val, size_t size);

#ifdef __cplusplus
};
#endif

#endif
