#ifndef _ERRNO_H
#define _ERRNO_H

#ifdef __cplusplus
extern "C" {
#endif

extern int __errno;

#define errno	__errno

#define EDOM	1
#define EILSEQ	2
#define ERANGE	3
#define EUNSUPP	16
#define EUNDEF	17

#ifdef __cplusplus
};
#endif

#endif	/*	_ERRNO_H	*/
