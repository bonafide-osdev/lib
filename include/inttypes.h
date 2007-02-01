#ifndef _INTTYPES_H
#define _INTTYPES_H

#include "stdint.h"

#if !defined(WCHAR_DEFINED) && !defined(__cplusplus)	// for the wcsto* functions
typedef __WCHAR_TYPE__ wchar_t;
#define WCHAR_DEFINED
#endif

struct _imaxdiv_t;
typedef struct _imaxdiv_t imaxdiv_t;

#define PRId8		"%hhd"
#define PRId16		"%hd"
#define PRId32		"%ld"

#define PRIi8		"%hhi"
#define PRIi16		"%hi"
#define PRIi32		"%li"

#define PRIdLEAST8	"%hhd"
#define PRIdLEAST16	"%hd"
#define PRIdLEAST32	"%ld"

#define PRIiLEAST8	"%hhi"
#define PRIiLEAST16	"%hi"
#define PRIiLEAST32	"%li"

#define PRIdFAST8	"%hhd"
#define PRIdFAST16	"%hd"
#define PRIdFAST32	"%ld"

#define PRIiFAST8	"%hhi"
#define PRIiFAST16	"%hi"
#define PRIiFAST32	"%li"

#define PRIdMAX		"%ld"
#define PRIiMAX		"%li"

#define PRIdPTR		"%ld"
#define PRIiPTR		"%li"

#define PRIo8		"%hho"
#define PRIo16		"%ho"
#define PRIo32		"%lo"

#define PRIu8		"%hhu"
#define PRIu16		"%hu"
#define PRIu32		"%lu"

#define PRIx8		"%hhx"
#define PRIx16		"%hx"
#define PRIx32		"%lx"

#define PRIX8		"%hhX"
#define PRIX16		"%hX"
#define PRIX32		"%lX"

#define PRIoLEAST8	"%hho"
#define PRIoLEAST16	"%ho"
#define PRIoLEAST32	"%lo"

#define PRIuLEAST8	"%hhu"
#define PRIuLEAST16	"%hu"
#define PRIuLEAST32	"%lu"

#define PRIxLEAST8	"%hhx"
#define PRIxLEAST16	"%hx"
#define PRIxLEAST32	"%lx"

#define PRIXLEAST8	"%hhX"
#define PRIXLEAST16	"%hX"
#define PRIXLEAST32	"%lX"

#define PRIoMAX		"%lo"
#define PRIuMAX		"%lu"
#define PRIxMAX		"%lx"
#define PRIXMAX		"%lX"

#define PRIoPTR		"%lo"
#define PRIuPTR		"%lu"
#define PRIxPTR		"%lx"
#define PRIXPTR		"%.4X"

#define SCNd8		"%hhd"
#define SCNd16		"%hd"
#define SCNd32		"%ld"

#define SCNi8		"%hhi"
#define SCNi16		"%hi"
#define SCNi32		"%li"

#define SCNdLEAST8	"%hhd"
#define SCNdLEAST16	"%hd"
#define SCNdLEAST32	"%ld"

#define SCNiLEAST8	"%hhi"
#define SCNiLEAST16	"%hi"
#define SCNiLEAST32	"%li"

#define SCNdFAST8	"%hhd"
#define SCNdFAST16	"%hd"
#define SCNdFAST32	"%ld"

#define SCNiFAST8	"%hhi"
#define SCNiFAST16	"%hi"
#define SCNiFAST32	"%li"

#define SCNdMAX		"%ld"
#define SCNiMAX		"%li"

#define SCNdPTR		"%ld"
#define SCNiPTR		"%li"

#define SCNo8		"%hho"
#define SCNo16		"%ho"
#define SCNo32		"%lo"

#define SCNu8		"%hhu"
#define SCNu16		"%hu"
#define SCNu32		"%lu"

#define SCNx8		"%hhx"
#define SCNx16		"%hu"
#define SCNx32		"%lu"

#define SCNoLEAST8	"%hho"
#define SCNoLEAST16	"%ho"
#define SCNoLEAST32	"%lo"

#define SCNuLEAST8	"%hhu"
#define SCNuLEAST16	"%hu"
#define SCNuLEAST32	"%lu"

#define SCNxLEAST8	"%hhx"
#define SCNxLEAST16	"%hx"
#define SCNxLEAST32	"%lx"

#define SCNoFAST8	"%hho"
#define SCNoFAST16	"%ho"
#define SCNoFAST32	"%lo"

#define SCNuFAST8	"%hhu"
#define SCNuFAST16	"%hu"
#define SCNuFAST32	"%lu"

#define SCNxFAST8	"%hhx"
#define SCNxFAST16	"%hx"
#define SCNxFAST32	"%lx"

#define SCNoMAX		"%lo"
#define SCNuMAX		"%lu"
#define SCNxMAX		"%lx"

#define SCNoPTR		"%lo"
#define SCNuPTR		"%lu"
#define SCNxPTR		"%lx"

intmax_t imaxabs(intmax_t j);
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom);
intmax_t strtoimax(const char *nptr, char **endptr, int base);
uintmax_t strtoumax(const char *nptr, char **endptr, int base);
intmax_t wcstoimax(const wchar_t *nptr, const wchar_t **endptr, int base);
uintmax_t wcstoumax(const wchar_t *nptr, const wchar_t **endptr, int base);

#endif	/*	_INTTYPES_H	*/
