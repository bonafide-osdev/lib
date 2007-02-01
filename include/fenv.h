#ifndef _FENV_H
#define _FENV_H

#include "sys/types.h"

struct _fenv_t;
struct _fexcept_t;
typedef struct _fenv_t fenv_t;
typedef struct _fexcept_t fexcept_t;

extern fenv_t *__fenvp;
extern fenv_t __fenv;	// the default environment
void __fenv_startup(void);

#define FE_DIVBYZERO	0x01
#define FE_INEXACT	0x02
#define FE_INVALID	0x04
#define FE_OVERFLOW	0x08
#define FE_UNDERFLOW	0x10

#define FE_ALL_EXCEPT	(FE_DIVBYZERO | FE_INEXACT | FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW)

#define FE_DOWNWARD	1
#define FE_TONEAREST	2
#define FE_TOWARDZERO	3
#define FE_UPWARD	4

#define FE_DFL_ENV	((const fenv_t*)&__fenv)

void feclearexcept(int excepts);
void fegetexceptflag(fexcept_t *flagp, int excepts);
void feraiseexcept(int excepts);
void fesetexceptflag(const fexcept_t *flagp, int excepts);
int fetestexcept(int excepts);
int fegetround(void);
int fesetround(void);
void fegetenv(fenv_t *envp);
int feholdexcept(fenv_t *envp);
void fesetenv(const fenv_t *envp);
void feupdateenv(const fenv_t *envp);

#endif	/* _FENV_H	*/
