#include "errno.h"

const char *__errstr[ENUMERRS] = {
	"Domain error",
	"Illegal sequence",
	"Range error",
	"Operation unsupported",
	"Undefined",
	"Bad file descriptor"
};

int __errno = 0;
