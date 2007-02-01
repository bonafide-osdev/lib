#include "time.h"
#include "sys/types.h"
#include "sys/os.h"
#include "stdio.h"

// The kernels count hundredths of a second from the start of year 0 (in the
// Gregorian calendar); time_t here is whole seconds from then. There are no
// time zones: local time is the CMOS clock's.

static const unsigned days_to_month[12] =
{
/*	jan  feb  mar  apr  may  jun  jul  aug  sep  oct  nov  dec  */
	0,
	31,
	31 + 28,
	31 + 28 + 31,
	31 + 28 + 31 + 30,
	31 + 28 + 31 + 30 + 31,
	31 + 28 + 31 + 30 + 31 + 30,
	31 + 28 + 31 + 30 + 31 + 30 + 31,
	31 + 28 + 31 + 30 + 31 + 30 + 31 + 31,
	31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30,
	31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30 + 31,
	31 + 28 + 31 + 30 + 31 + 30 + 31 + 31 + 30 + 31 + 30
};
static const char *wday_shortname[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *mon_shortname[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

static struct tm tmreturn;   //shared between localtime and gmtime
static char time_string[32]; //shared between asctime and ctime

static bool leap_year(time_t year){
	return (!(year % 4) && (year % 100)) || !(year % 400);
}

time_t time(time_t *timer){
	u64 now;
	if(!get_time(&now)){
		return 0;
	}
	now /= 100;
	if(timer != NULL){
		*timer = now;
	}
	return now;
}

struct tm *gmtime(const time_t *timer){
	time_t t = *timer;
	time_t year;
	unsigned days, len;

	// Leap years repeat every 400 years: 146097 days, which is whole weeks too
	const time_t cycle = 146097LL * 24 * 60 * 60;
	year = (t / cycle) * 400;
	t %= cycle;
	if (t < 0) { // before year 0
		t += cycle;
		year -= 400;
	}

	tmreturn.tm_sec = t % 60;
	t /= 60;
	tmreturn.tm_min = t % 60;
	t /= 60;
	tmreturn.tm_hour = t % 24;
	t /= 24;	// days since the start of year 0, a Saturday

	tmreturn.tm_wday = (t + 6) % 7;
	tmreturn.tm_isdst = 0;

	days = t;
	while (days >= (len = leap_year(year) ? 366 : 365)) {
		days -= len;
		year++;
	}
	tmreturn.tm_year = year - 1900;
	tmreturn.tm_yday = days;

	for(tmreturn.tm_mon = 11; tmreturn.tm_mon > 0; tmreturn.tm_mon--){
		unsigned start = days_to_month[tmreturn.tm_mon];
		if (tmreturn.tm_mon >= 2 && leap_year(year))
			start++;
		if (days >= start) {
			days -= start;
			break;
		}
	}
	tmreturn.tm_mday = days + 1;
	return &tmreturn;
}

struct tm *localtime(const time_t *timer){
	return gmtime(timer);
}

char *asctime(const struct tm *tmptr){
	snprintf(time_string, sizeof(time_string), "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
		wday_shortname[tmptr->tm_wday],
		mon_shortname[tmptr->tm_mon],
		tmptr->tm_mday, tmptr->tm_hour,
		tmptr->tm_min, tmptr->tm_sec,
		1900 + tmptr->tm_year);
	return time_string;
}

char *ctime (const time_t *timer){
	return asctime(localtime(timer));
}
