#ifndef _ERRNO_H
#define _ERRNO_H

extern int __errno;

#define errno	__errno

#define EDOM	1
#define EILSEQ	2
#define ERANGE	3
#define EUNSUPP	16
#define EUNDEF	17

#endif	/*	_ERRNO_H	*/
