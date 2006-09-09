#ifndef _MATH_H
#define _MATH_H

#include "errno.h" // for EDOM and ERANGE

// (what the compiler uses to work out a float or a double)
#if __FLT_EVAL_METHOD__ == 0
#define float_t	float
#define double_t double
#elif __FLT_EVAL_METHOD__ == 1
#define float_t double
#define double_t double
#else
#define float_t long double
#define double_t long double
#endif

// the biggest values (really they're overflows)
#define HUGE_VAL	(__builtin_huge_val())
#define HUGE_VALF	(__builtin_huge_valf())
#define HUGE_VALL	(__builtin_huge_vall())
// a value thats represents infinity
#define INFINITY	(__builtin_inff())
// Not a number
#define NAN	(__builtin_nanf(""))

// some vital constants
#define M_E	2.7182818284590452354	// natural logarithm base
#define M_LOG2E	1.4426950408889634074	// log base 2 of e
#define M_LOG10E	0.43429448190325182765	// log base 10 of e
#define M_LN2	0.69314718055994530942	// natural log of 2
#define M_LN10	2.30258509299404568402	// natural log of 10
#define M_PI	3.14159265358979323846	// pi
#define M_PI_2	1.57079632679489661923	// pi/2
#define M_PI_4	0.78539816339744830962	// pi/4
#define M_1_PI	0.31830988618379067154	// 1/pi
#define M_2_PI	0.63661977236758134308	// 2/pi
#define M_2_SQRTPI	1.12837916709551257390	// 2/sqrt(pi)
#define M_SQRT2	1.41421356237309504880	// sqrt(2)
#define M_SQRT1_2	0.70710678118654752440	// 1/sqrt(2)
// and the extra long values for long double
#define M_El	2.7182818284590452353602874713526625L
#define M_LOG2El	1.4426950408889634073599246810018921L
#define M_LOG10El	0.4342944819032518276511289189166051L
#define M_LN2l	0.6931471805599453094172321214581766L
#define M_LN10l	2.3025850929940456840179914546843642L
#define M_PIl	3.1415926535897932384626433832795029L
#define M_PI_2l	1.5707963267948966192313216916397514L
#define M_PI_4l	0.7853981633974483096156608458198757L
#define M_1_PIl	0.3183098861837906715377675267450287L
#define M_2_PIl	0.6366197723675813430755350534900574L
#define M_2_SQRTPIl	1.1283791670955125738961589031215452L
#define M_SQRT2l	1.4142135623730950488016887242096981L
#define M_SQRT1_2l	0.7071067811865475244008443621048490L

#define FP_ILOGB0	INT_MIN
#define FP_ILOGBNAN	INT_MAX

#define MATH_ERRNO	1
#define MATH_ERREXCEPT	2

// (only errno's used so far)
#define math_errhandling	MATH_ERRNO

enum { FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL, FP_NORMAL };
#define FP_NAN	FP_NAN
#define FP_INFINITE	FP_INFINITE
#define FP_ZERO	FP_ZERO
#define FP_SUBNORMAL	FP_SUBNORMAL
#define FP_NORMAL	FP_NORMAL

#define fpclassify(x)	__builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define isfinite(x)	__builtin_isfinite(x)
#define isinf(x)	__builtin_isinf(x)
#define isnan(x)	__builtin_isnan(x)
#define isnormal(x)	__builtin_isnormal(x)
#define signbit(x)	__builtin_signbit(x)

double acos(double x);
float acosf(float x);
long double acosl(long double x);

double asin(double x);
float asinf(float x);
long double asinl(long double x);

double atan(double x);
float atanf(float x);
long double atanl(long double x);

double atan2(double x, double y);
float atan2f(float x, float y);
long double atan2l(long double x, long double y);

double cos(double x);
float cosf(float x);
long double cosl(long double x);

double sin(double x);
float sinf(float x);
long double sinl(long double x);

double tan(double x);
float tanf(float x);
long double tanl(long double x);

double acosh(double x);
float acoshf(float x);
long double acoshl(long double x);

double asinh(double x);
float asinhf(float x);
long double asinhl(long double x);

double atanh(double x);
float atanhf(float x);
long double atanhl(long double x);

double cosh(double x);
float coshf(float x);
long double coshl(long double x);

double sinh(double x);
float sinhf(float x);
long double sinhl(long double x);

double exp(double x);
float expf(float x);
long double expl(long double x);

double exp2(double x);
float exp2f(float x);
long double exp2l(long double x);

double expm1(double x);
float expm1f(float x);
long double expm1l(long double x);

double frexp(double x);
float frexpf(float x);
long double frexpl(long double x);

double ilogb(double x);
float ilogbf(float x);
long double ilogbl(long double x);

double ldexp(double x, int exp);
float ldexpf(float x, int exp);
long double ldexpl(long double x, int exp);

double log(double x);
float logf(float x);
long double logl(long double x);

double log10(double x);
float log10f(float x);
long double log10l(long double x);

double log1p(double x);
float log1pf(float x);
long double log1pl(long double x);

double log2(double x);
float log2f(float x);
long double log2fl(long double x);

double logb(double x);
float logbf(float x);
long double logbl(long double x);

double modf(double value, double *iptr);
float modff(float value, float *iptr);
long double modfl(long double value, long double *iptr);

double scalbn(double x, int n);
float scalbnf(float x, int n);
long double scalbnl(long double x, int n);
double scalbln(double x, long int n);
float scalblnf(float x, long int n);
long double scalblnl(long double x, long int n);

double cbrt(double x);
float cbrtf(float x);
long double cbrtl(long double x);

double fabs(double x);
float fabsf(float x);
long double fabsl(long double x);

double hypot(double x, double y);
float hypotf(float x, float y);
long double hypotl(long double x, long double y);

double pow(double x, double y);
float powf(float x, float y);
long double powl(long double x, long double y);

double sqrt(double x);
float sqrtf(float x);
long double sqrtl(long double x);

double erf(double x);
float erff(float x);
long double erfl(long double x);

double erfc(double x);
float erfcf(float x);
long double erfcl(long double x);

double lgamma(double x);
float lgammaf(float x);
long double lgammal(long double x);

double tgamma(double x);
float tgammaf(float x);
long double tgammal(long double x);

double ceil(double x);
float ceilf(float x);
long double ceill(long double x);

double floor(double x);
float floorf(float x);
long double floorl(long double x);

double nearbyint(double x);
float nearbyintf(float x);
long double nearbyintl(long double x);

double rint(double x);
float rintf(float x);
long double rintl(long double x);

long int lrint(double x);
long int lrintf(float x);
long int lrintl(long double x);
long long int llrint(double x);
long long int llrintf(float x);
long long int llrintl(long double x);

double round(double x);
float roundf(float x);
long double roundl(long double x);

long int lround(double x);
long int lroundf(float x);
long int lroundl(long double x);
long long int llround(double x);
long long int llroundf(float x);
long long int llroundl(long double x);

double trunc(double x);
float truncf(float x);
long double truncl(long double x);

double fmod(double x, double y);
float fmodf(float x, float y);
long double fmodl(long double x, long double y);

double remainder(double x, double y);
float remainderf(float x, float y);
long double remainderl(long double x, long double y);

double remquo(double x, double y, int *quo);
float remquof(float x, float y, int *quo);
long double remquol(long double x, long double y, int *quo);

double copysign(double x, double y);
float copysignf(float x, float y);
long double copysignl(long double x, long double y);

double nan(const char *tagp);
float nanf(const char *tagp);
long double nanl(const char *tagp);

double nextafter(double x, double y);
float nextafterf(float x, float y);
long double nextafterl(long double x, long double y);

double nexttoward(double x, double y);
float nexttowardf(float x, float y);
long double nexttowardl(long double x, long double y);

double fdim(double x, double y);
float fdimf(float x, float y);
long double fdiml(long double x, long double y);

double fmax(double x, double y);
float fmaxf(float x, float y);
long double fmaxl(long double x, long double y);

double fmin(double x, double y);
float fminf(float x, float y);
long double fminl(long double x, long double y);

double fma(double x, double y, double z);
float fmaf(float x, float y, float z);
long double fmal(long double x, long double y, long double z);

// (none of these raise an exception for something that's not a number)
#define isgreater(x, y)		__builtin_isgreater(x, y)
#define isgreaterequal(x, y)	__builtin_isgreaterequal(x, y)
#define isless(x, y)		__builtin_isless(x, y)
#define islessequal(x, y)	__builtin_islessequal(x, y)
#define islessgreater(x, y)	__builtin_islessgreater(x, y)
// if either's not a number
#define isunordered(x, y)	__builtin_isunordered(x, y)

#endif	/*	_MATH_H	*/
