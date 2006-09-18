// this is where extra functions (that dont really have a home) live
#include "extra/extra.h"
#include "ctype.h"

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

void * memsetw(void *dest, int val, size_t size) {
	u16 *d = dest;
	for(size_t i = 0; i < size; i++){
		d[i] = (u16)val;
	}
	return dest;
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
