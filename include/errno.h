#ifndef _ERRNO_H
#define _ERRNO_H

#ifdef __cplusplus
extern "C" {
#endif

extern int __errno;

#define errno	__errno

#define EDOM		1
#define EILSEQ		2
#define ERANGE		3
#define EUNSUPP		4
#define EUNDEF		5
#define EBADF		6
#define ENOMEM		7
#define EEXIST		8
#define EINVAL		9
#define EIO		10
#define ENOENT		11
#define EINTR		12
#define ENOTTY		13

#define ENUMERRS	(ENOTTY - EDOM + 1)	// how many error numbers there are

// Their messages, from EDOM on (strerror)
extern const char *__errstr[];

#ifdef __cplusplus
};
#endif

#endif	/*	_ERRNO_H	*/
