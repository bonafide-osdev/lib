#ifndef _CTYPE_H
#define _CTYPE_H

#ifdef __cplusplus
extern "C" {
#endif

static inline int iscntrl(int c)
{
	return( c == 127 || ( c >= 0 && c <= 31 ));
}

static inline int isdigit(int c)
{
	return( c >= '0' && c <= '9' );
}

static inline int isspace(int c)
{
	return( c == ' ' || c == '\f' || c == '\n' || c == '\r' || c == '\t' || c == '\v' );
}

static inline int isblank(int c)
{
	return( c == ' ' || c == '\t' );
}

static inline int islower(int c)
{
	return( c >= 'a' && c <= 'z' );
}

static inline int isupper(int c)
{
	return( c >= 'A' && c <= 'Z' );
}

static inline int isalpha(int c)
{
	return( isupper(c) || islower(c) );
}

static inline int isalnum(int c)
{
	return( isalpha(c) || isdigit(c) );
}

static inline int isprint(int c)
{
	return( c >= 0x20 && c <= 0x7E );
}

static inline int isgraph(int c)
{
	return( isprint(c) && c != ' ' );
}

static inline int ispunct(int c)
{
	return( isprint(c) && !isspace(c) && !isalnum(c) );
}

static inline int isxdigit(int c)
{
	return( isdigit(c) || ( c >= 'A' && c <= 'F' ) || ( c >= 'a' && c <= 'f' ));
}

static inline int tolower(int c)
{
	if( isupper(c) )
	{
		return 'a' - 'A' + c;
	}
	return c;
}

static inline int toupper(int c)
{
	if( islower(c) )
	{
		return 'A' - 'a' + c;
	}
	return c;
}

#ifdef __cplusplus
};
#endif

#endif	/*	_CTYPE_H	*/
