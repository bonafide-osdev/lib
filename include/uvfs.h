#ifndef user_vfs_h
#define user_vfs_h

#include "types.h"

thread_num get_vfs(void);

// What a disk driver asks the VFS to look for a file system with
typedef struct {
	thread_num device_handler;
	
	u32 readcode, writecode;
} detectfs_request;

#endif
