#ifndef _STDIO_H
#define _STDIO_H

#include "malloc.h"
#include "types.h"
#include "errno.h"
#include "stdarg.h"
#include "limits.h"
#include "ctype.h"

#ifdef __cplusplus
extern "C" {
#endif

//typedef unsigned size_t;
typedef u64 fpos_t;
/*
typedef struct
{
	fpos_t filepos;
	u8 *buffer;
	u32 buffersize;
	u32 err;
	u8 eof;
} FILE;
*/

typedef struct FILE;

 int remove(const char *filename);
 int rename(const char *old, const char *new);
 FILE *tmpfile(void);
 char *tmpnam(char *s);
 int fclose(FILE *stream);
 FILE *fopen(const char *filename, const char *mode);
 FILE *freopen(const char *filename, const char *mode, FILE *stream);
 int setvbuf(FILE *stream, char *buf, int mode, size_t size);
 void setbuf(FILE *stream, char *buf);
 int fprintf(FILE *stream, const char *format, ...);
 int fscanf(FILE *stream, const char *format, ...);
 int snprintf(char *s, size_t n, const char *format, ...);
 int sprintf(char *s, const char *format, ...);
 int sscanf(char *s, const char *format, ...);
 int vfprintf(FILE *stream, const char *format, va_list arg);
 int vfscanf(FILE *stream, const char *format, va_list arg);
 int vprintf(const char *format, va_list arg);
int vscanf(const char *format, va_list arg);
int vsnprintf(char *s, size_t n, const char *format, va_list arg);
int vsprintf(char *s, const char *format, va_list arg);

#ifndef NULL
#define NULL	0
#endif	/*	NULL	*/

#define _IOFBF	1
#define _IOLBF	2
#define _IONBF	3

#define BUFSIZ	1024

#define EOF	((int)-1)

#define FOPEN_MAX	1024

#define FILENAME_MAX	256

#define L_tmpnam	20

#define SEEK_CUR	10
#define SEEK_END	11
#define SEEK_SET	12

#define TMP_MAX		1000	/* temporary file names formatted as: tmpXXXpppppppppp,
							 * where XXX is always a three digit integer,
							 * and pppppppppp is the PID of the currently running
							 * process (zero padded to 10 digits) */

#define stderr	(&__fdesc[0])
#define stdin	(&__fdesc[1])
#define stdout	(&__fdesc[2])

//#define printf(format, ...)	fprintf(stdout, format, ##__VA_ARGS__)
#define scanf(format, ...)	fscanf(stdin, format, ##__VA_ARGS__)

#ifdef __cplusplus
};
#endif

#endif	/* _STDIO_H	*/
