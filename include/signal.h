#ifndef _SIGNAL_H
#define _SIGNAL_H

typedef void(*__sig_handler)(int);
typedef __volatile__ int sig_atomic_t;

void __sig_dodefault(int);
void __sig_err(int);
void __sig_ignore(int);

#define SIG_DFL	__sig_dodefault
#define SIG_ERR	__sig_err
#define SIG_IGN	__sig_ignore

#define SIGABRT	1
#define SIGFPE	2
#define SIGILL	3
#define SIGINT	4
#define SIGSEGV	5
#define SIGTERM	6
#define SIGKILL	9

__sig_handler signal(int sig, __sig_handler func);
int raise(int sig);

#endif	/* _SIGNAL_H	*/
