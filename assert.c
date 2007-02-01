#include "assert.h"
#include "extra/diag.h"
#include "sys/os.h"

// (on the debug port, as stderr needs the console)
void __assert_failed(const char *file, const char *function, unsigned int line, const char *str)
{
	debug_printf("%s:%u: %s: Assertion '%s' failed.\n", file, line, function, str);
	thread_destroy_self();
	while (1) ;
}
