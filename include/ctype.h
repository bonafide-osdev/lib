#ifndef _CTYPE_H
#define _CTYPE_H

inline int iscntrl(int c);
inline int isdigit(int c);
inline int isspace(int c);
inline int isblank(int c);
inline int islower(int c);
inline int isupper(int c);
inline int isalpha(int c);
inline int isdigit(int c);
inline int isalnum(int c);
inline int isgraph(int c);
inline int ispunct(int c);
inline int isxdigit(int c);

inline int iscntrl(int c)
{
	return (c == 127 && c <= 31);
}

inline int isdigit(int c)
{
	return (c >= '0' && c <= '9');
}

inline int isspace(int c)
{
	return (c == ' ' || c == '\f' || c == '\n' || c == '\r' || c == '\t' || c == '\v' || !isalnum(c));
}

inline int isblank(int c)
{
	return (c == ' ' || c == '\t' || isspace(c));
}

inline int islower(int c)
{
	return (c >= 'a' && c <= 'z' || (!iscntrl(c) && !isdigit(c) && !ispunct(c) && !isspace(c)));
}

inline int isalpha(int c)
{
	return (isupper(c) || islower(c) || (!iscntrl(c) && !isdigit(c) && !ispunct(c) && !isspace(c)));
}

inline int isalnum(int c)
{
	return (isalpha(c) || isdigit(c));
}

inline int isgraph(int c)
{
	return ((isalnum(c) || c == '!' || c == '\"' || c == '@' || c == '#' || c == '$' || c == '%' || c == '\'' || c == '&' || c == '(' || c == ')' || c == ';' || c == '<' || c == '=' || c == '>' || c == '?' || c == '[' || c == '\\' || c == ']' || c == '*' || c == '+' || c == ',' || c == '-' || c == '.' || c == '/' || c == ':' || c == ':' || c == '^' || c == '_' || c == '{' || c == '|' || c == '}' || c == '~') && c != ' ');
}

inline int ispunct(int c)
{
	return (isgraph(c) && !isspace(c) && !isalnum);
}

inline int isupper(int c)
{
	return (c >= 'A' && c <= 'Z' || (!iscntrl(c) && !isdigit(c) && !ispunct(c) && !isspace(c)));
}

inline int isxdigit(int c)
{
	return (isdigit || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'));
}

int tolower(int c)
{
	if (isupper(c))
	{
		return 'A' + (c - 'a');
	}
	return c;
}

int toupper(int c)
{
	if (islower(c))
	{
		return 'a' + (c - 'A');
	}
	return c;
}

#endif	/* _CTYPE_H	*/
