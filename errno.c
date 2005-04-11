#include "errno.h"

const char *__errstr[ENUMERRS] = {
	"Domain error",
	"Illegal sequence",
	"Range error",
	"Operation unsupported",
	"Undefined",
	"Bad file descriptor",
	"Not enough memory",
	"File already exists",
	"Invalid argument",
	"Input/output error",
	"No such file or directory",
	"Interrupted",
	"Not a terminal"
};

int __errno = 0;
