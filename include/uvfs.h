#ifndef user_vfs_h
#define user_vfs_h

#include "types.h"

#define MAX_PATH	4096

#define CODE_vfs_read			0x01
#define CODE_vfs_write			0x02
#define CODE_vfs_create			0x03
#define CODE_vfs_rename			0x04
#define CODE_vfs_delete			0x08
#define CODE_vfs_list			0x10
#define CODE_vfs_mkdir			0x20

#define CODE_vfs_add_drive		0x80
#define CODE_vfs_remove_drive	0x81
#define CODE_vfs_removed		0x82
#define CODE_vfs_add_fs			0xFE
#define CODE_vfs_detect_fs		0xFF

#define CODE_vfs_request		0x05
#define CODE_vfs_request_paths		0x06

#define CODE_vfs_reg_reply		0x01


thread_num get_vfs(void);

// What a disk driver asks the VFS to look for a file system with
typedef struct {
	thread_num device_handler;
	u32 did;
} detectfs_request;

typedef struct
{
	thread_num device_handler;
	u32 did;
} drivereg_request;

// A request the VFS passes on to a file system
typedef struct
{
	enum { READ, WRITE, LIST, DELETE, RENAME, MKDIR } type;
	thread_num handler;
	u64 offset;			// the offset into the file to act upon (ignored for LIST, DELETE, and RENAME)
	u64 length;			// the length of the act for READ/WRITE, the maximum directory listing length for LIST (ignored for DELETE and RENAME)
} vfs_fs_request;

#endif
