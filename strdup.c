// This is in a separate file because using it pulls in malloc

#include "string.h"
#include "stdlib.h"

char * strndup(const char * str, size_t n) {
	const char * end = memchr(str, '\0', n);
	size_t len = (end == NULL) ? n : (size_t)(end - str);
	char * result = malloc(len + 1);
	if (result == NULL) return NULL;
	memcpy(result, str, len);
	result[len] = '\0';
	return result;
}

char * strdup(const char * str) {
	return strndup(str, strlen(str));
}
