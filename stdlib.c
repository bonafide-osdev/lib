#include "stdlib.h"

#define __STDLIB_STRTOD_STATE_INITIAL	0
#define __STDLIB_STRTOD_STATE_SUBJECT	1

static unsigned char __stdlib_valid_float_char(char c)
{
	return (c == '-' || c == '+' || c == '.' || c == 'x' || c == 'X' || isdigit(c) || c == 'e' || c == 'E');
}

static unsigned char __stdlib_isnan(const char *ptr)
{
	char str[16];
	strncpy(str, ptr, sizeof(str) - 1);
	str[sizeof(str) - 1] = '\0';
	if (strcmp(strlwr(str), "nan"))
	{
		return 0;
	}
	return 1;
}

static unsigned char __stdlib_isinf(const char *ptr)
{
	char str[16];
	strncpy(str, ptr, sizeof(str) - 1);
	str[sizeof(str) - 1] = '\0';
	if (strcmp(strlwr(str), "inf") && strcmp(strlwr(str), "infinity"))
	{
		return 0;
	}
	return 1;
}

static double __stdlib_exp(unsigned char base, int pos)
{
	double result = 1.0;
	int i;

	for (i = 0; i < abs(pos); i++)
	{
		if (pos > 0)
		{
			result *= base;
		}
		else
		{
			result /= base;
		}
	}

	return result;
}

static int __stdlib_strtod(const char *nptr, double *val)
{
	int errnum = 0;
	int state = __STDLIB_STRTOD_STATE_INITIAL;
	char subject[1024];
	int i = 0;
	int j = 0;
	unsigned char sign = 0;
	unsigned char base = 10;
	int exponent = 0;
	int unitpos = 0;	// marks the unit place index
	int exppos = 0;		// marks the exponent place index

	subject[0] = '\0';
	for (i = 0; nptr[i] != '\0' && j < (int)sizeof(subject) - 1; i++)
	{
		if (state == __STDLIB_STRTOD_STATE_INITIAL)
		{
			if (!isspace(nptr[i]))
			{
				state = __STDLIB_STRTOD_STATE_SUBJECT;
				if (__stdlib_isnan(&nptr[i]))
				{
					*val = NAN;
					return errnum;
				}
				else if (__stdlib_isinf(&nptr[i]))
				{
					*val = INFINITY;
					return errnum;
				}
			}
		}
		if (state == __STDLIB_STRTOD_STATE_SUBJECT)
		{
			if (!__stdlib_valid_float_char(nptr[i]))
			{
				subject[j] = '\0';
				j++;
				break;
			}
			if (nptr[i] == 'e')
			{
				exppos = j;
			}
			else if (isdigit(nptr[i]))
			{
				subject[j] = nptr[i];
				j++;
			}
			else if (nptr[i] == '-')
			{
				sign = 1;
			}
			else if (nptr[i] == 'x')
			{
				base = 16;
			}
			else if (nptr[i] == '.')
			{
				unitpos = j - 1;
			}
		}
	}
	if (j == 0 || subject[j - 1] != '\0')
	{
		// the string ended without a character that stops the number:
		// terminate and count it as the loop's stopping case does
		subject[j] = '\0';
		j++;
	}
	if (!exppos)	// no exponent specified
	{
		exppos = j - 1;
	}
	*val = 0.0;
	if (strcmp(subject, ""))
	{
		for (i = 0; i < exppos; i++)
		{
			*val += __stdlib_exp(base, unitpos - i) * (subject[i] - '0');
		}
		for (i = exppos; i < j - 1; i++)
		{
			exponent += (int)__stdlib_exp(base, (j - 2) - i) * (subject[i] - '0');
		}
		if (exponent)
		{
			*val *= __stdlib_exp(base, exponent);
		}
	}

	if (sign)
	{
		*val = -*val;
	}

	return errnum;
}

int abs(int j)
{
	return j < 0 ? -j : j;
}

double atof(const char *nptr)
{
	double ret = 0.0;

	__stdlib_strtod(nptr, &ret);
	return ret;
}


