#ifndef user_strings_h
#define user_strings_h

#include "types.h"
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#define restrict
#endif

char * memcpy(void *dest, const void *src, size_t size);
int memcmp(const void *s, const void *t, size_t count);
char *memset(void *dest, int val, size_t size);
char *memsetw(void *dest, int val, size_t size);

char * strcpy(char *str1, const char *str2);
char * strncpy(char *str1, const char *str2, size_t count);
int strcmp(const char *s, const char *t);
size_t strlen(const char *str);

char * strdup(const char * str);
char * strcat (char *restrict to, const char *restrict from);

int sprintf(char * result, const char *frmt,...);
int vsprintf(char * result, const char *frmt, const va_list args);

#ifdef __cplusplus
};
#endif

#endif
