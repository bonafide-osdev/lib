#include "fenv.h"

struct _fenv_t
{
	u8 bogus;
};

struct _fexcept_t
{
	u8 bogus;
};

fenv_t __fenv;
fenv_t *__fenvp;

void __fenv_startup(void)
{
	__fenvp = &__fenv;
}
