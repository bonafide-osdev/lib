#ifndef _SETJMP_H
#define _SETJMP_H

typedef int jmp_buf[10];

int setjmp( jmp_buf ) __attribute__((__returns_twice__));
void longjmp( jmp_buf, int ) __attribute__((__noreturn__));

#endif	/*	_SETJMP_H	*/
