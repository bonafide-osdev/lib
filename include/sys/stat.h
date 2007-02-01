#ifndef _SYS_STAT_H
#define _SYS_STAT_H

#include "sys/types.h"

struct stat {
	dev_t st_dev; // the device that the file is on
	ino_t st_ino; // its serial number
	mode_t st_mode;
	nlink_t st_nlink; // how many (hard) links there are to it
	uid_t st_uid; // whose it is
	gid_t st_gid;
	off_t st_size; // for a file, its size in bytes. For a symbolic link, how long the path in it is
	time_t st_atime; // when it was last read
	time_t st_mtime; // when it was last written to
	time_t st_ctime; // when its status last changed
};

#endif
