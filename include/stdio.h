#ifndef _STDIO_H
#define _STDIO_H

#include "malloc.h"
#include "types.h"
#include "errno.h"
#include "stdarg.h"
#include "limits.h"
#include "string.h"
#include "stdlib.h"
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

struct _FILE;
typedef struct _FILE FILE;

extern int __ndesc;
extern FILE *__desc;

int remove(const char *filename);
int rename(const char *old, const char *newname);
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
int sscanf(const char *s, const char *format, ...);
int vfprintf(FILE *stream, const char *format, va_list arg);
int vfscanf(FILE *stream, const char *format, va_list arg);
int vprintf(const char *format, va_list arg);
int vscanf(const char *format, va_list arg);
int vsnprintf(char *s, size_t n, const char *format, va_list arg);
int vsprintf(char *s, const char *format, va_list arg);
int vsscanf(const char *s, const char *format, va_list arg);
int fflush(FILE *stream);
int fgetc(FILE *stream);
char *fgets(char *s, int n, FILE *stream);
int fputc(int c, FILE *stream);
int fputs(const char *s, FILE *stream);
#define getc(stream)	fgetc(stream)
#define getchar()	fgetc(stdin)
char *gets(char *s);
#define putc(c, stream)	fputc(c, stream)
#define putchar(c)	fputc(c, stdout)
#define puts(s)		fputs(s, stdout)
int ungetc(int c, FILE *stream);
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite(void *ptr, size_t size, size_t nmemb, FILE *stream);
int fgetpos(FILE *stream, fpos_t *pos);
int fseek(FILE *stream, long int offset, int whence);
int fsetpos(FILE *stream, const fpos_t *pos);
long int ftell(FILE *stream);
void rewind(FILE *stream);
void clearerr(FILE *stream);
int feof(FILE *stream);
int ferror(FILE *stream);
void perror(const char *s);

void __stdio_cleanup_handles(void);

// Set up and tear down stdio's streams
void __stdio_startup(void);
void __stdio_shutdown(void);
int fgetc(FILE *stream);
char *fgets(char *s, int n, FILE *stream);
int fputc(int c, FILE *stream);
int fputs(const char *s, FILE *stream);
#define getc(stream)	fgetc(stream)
#define getchar()	fgetc(stdin)
char *gets(char *s);
#define putc(c, stream)	fputc(c, stream)
#define putchar(c)	fputc(c, stdout)
#define puts(s)		fputs(s, stdout)
int ungetc(int c, FILE *stream);

#ifndef NULL
#define NULL	0
#endif	/*	NULL	*/

#define _IOFBF	1
#define _IOLBF	2
#define _IONBF	3

#define __FMODE_R	0x01
#define __FMODE_W	0x02
#define __FMODE_B	0x04
#define __FMODE_A	0x08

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

#define stderr	(&__desc[0])
#define stdin	(&__desc[1])
#define stdout	(&__desc[2])

#define printf(format, ...)	fprintf(stdout, format, ##__VA_ARGS__)
#define scanf(format, ...)	fscanf(stdin, format, ##__VA_ARGS__)

#ifdef __cplusplus
};
#endif

#endif	/* _STDIO_H	*/
