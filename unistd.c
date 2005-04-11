#include "errno.h"
#include "unistd.h"

int isatty(int fildes)
{
	(void)fildes;
	/* FILE *file = getfilefrom(fildes);
	if(file == stdin || file == stdout || file == stderr)
		return 1;
	*/
	errno = ENOTTY;
	return 0;
}
