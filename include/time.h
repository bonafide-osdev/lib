#ifndef user_time_h
#define user_time_h

#include "sys/types.h"

typedef unsigned long clock_t;

#define CLK_TCK 100

struct tm {
   int tm_hour;   /* hour (0 - 23) */
   int tm_isdst;  /* daylight saving time enabled/disabled */
   int tm_mday;   /* day of month (1 - 31) */
   int tm_min;    /* minutes (0 - 59) */
   int tm_mon;    /* month (0 - 11 : 0 = January) */
   int tm_sec;    /* seconds (0 - 59) */
   int tm_wday;   /* Day of week (0 - 6 : 0 = Sunday) */
   int tm_yday;   /* Day of year (0 - 365) */
   int tm_year;   /* Year less 1900 */
};



time_t time(time_t *timer);
struct tm *localtime(const time_t *timer); 
struct tm *gmtime(const time_t *timer); 
char *asctime(const struct tm *tmptr); 
char *ctime (const time_t *timer);

// (these aren't written yet)
clock_t clock(void);
double difftime(time_t time1, time_t time0);
time_t mktime(struct tm *tm);
size_t strftime(char *s, size_t max, const char *format, const struct tm *tm);

#endif

