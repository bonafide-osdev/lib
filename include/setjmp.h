#ifndef _SETJMP_H
#define _SETJMP_H

struct _jmp_buf;
typedef struct _jmp_buf jmp_buf;

#define set_jmp(env)
void longjmp(jmp_buf env, int val);

#endif	/*	_SETJMP_H	*/
