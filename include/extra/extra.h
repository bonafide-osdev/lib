#ifndef extra_extra_h
#define extra_extra_h

#include "sys/types.h"

#ifdef __cplusplus
extern "C" {
#endif

// strcmp, ignoring case
int strcasecmp(const char *str1, const char *str2);
char *strlwr(char *s);
char *strupr(char *s);
// size 16-bit values
void *memsetw(void *dest, int val, size_t size);

#ifdef __cplusplus
}
#endif

#endif
