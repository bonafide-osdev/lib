#ifndef user_strings_h
#define user_strings_h

#include "types.h"
#include "ctype.h"
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#define restrict
#endif

void * memcpy(void *dest, const void *src, size_t size);
int memcmp(const void *s, const void *t, size_t count);
void *memset(void *dest, int val, size_t size);
void *memsetw(void *dest, int val, size_t size);
void * memmove(void * dest, const void * src, size_t size);
void *memchr(const void *s, int c, size_t size);

char * strcpy(char *str1, const char *str2);
char * strncpy(char *str1, const char *str2, size_t count);
int strcmp(const char *s, const char *t);
int strncmp(const char *cs, const char *ct, size_t count);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
size_t strlen(const char *str);
int strcasecmp(const char * str1, const char * str2);
char * strstr(const char * str1, const char * str2);

char * strdup(const char * str);
char * strcat (char * to, const char * from);

int sprintf(char * result, const char *frmt,...);
int vsprintf(char * result, const char *frmt, const va_list args);

char *strlwr(char *s);
char *strupr(char *s);
size_t strspn(const char *s, const char *accept);
size_t strcspn(const char *s, const char *reject);
char *strncat(char *dest, const char *src, size_t n);
char *strpbrk(const char *s, const char *accept);

char *strerror(int errnum);

#ifdef __cplusplus
};
#endif

#endif
