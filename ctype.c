#include "ctype.h"


int iscntrl(int c)
{
	return( c == 127 || ( c >= 0 && c <= 31 ));
}

int isdigit(int c)
{
	return( c >= '0' && c <= '9' );
}

int isspace(int c)
{
	return( c == ' ' || c == '\f' || c == '\n' || c == '\r' || c == '\t' || c == '\v' );
}

int isblank(int c)
{
	return( c == ' ' || c == '\t' );
}

int islower(int c)
{
	return( c >= 'a' && c <= 'z' );
}

int isupper(int c)
{
	return( c >= 'A' && c <= 'Z' );
}

int isalpha(int c)
{
	return( isupper(c) || islower(c) );
}

int isalnum(int c)
{
	return( isalpha(c) || isdigit(c) );
}

int isgraph(int c)
{
	return( isprint(c) && c != ' ' );
}

int ispunct(int c)
{
	return( isprint(c) && !isspace(c) && !isalnum(c) );
}

int isxdigit(int c)
{
	return( isdigit(c) || ( c >= 'A' && c <= 'F' ) || ( c >= 'a' && c <= 'f' ));
}

int tolower(int c)
{
	if( isupper(c) )
	{
		return 'a' - 'A' + c;
	}
	return c;
}

int toupper(int c)
{
	if( islower(c) )
	{
		return 'A' - 'a' + c;
	}
	return c;
}

int isprint(int c)
{
	return( c >= 0x20 && c <= 0x7E );
}

