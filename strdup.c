// This is in a separate file because using it pulls in malloc

#include "string.h"
#include "malloc.h"

char * strdup(const char * str) {
	char * result = malloc(strlen(str) + 1);
	return strcpy(result, str);
}
