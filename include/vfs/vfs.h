#ifndef vfs_h
#define vfs_h

// libvfs: asking the VFS for files (paths start with their mount point, :name:);
// and the messages the VFS, its file systems and disk drivers send each other
// (they were in uvfs.h)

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
#define CODE_vfs_remove_drive		0x81
#define CODE_vfs_removed		0x82
#define CODE_vfs_add_fs			0xFE
#define CODE_vfs_detect_fs		0xFF

#define CODE_vfs_request		0x05
#define CODE_vfs_request_paths		0x06

#define CODE_vfs_reg_reply		0x01

#define VFS_VERSION	"0.1-Scott"
#define VFS_IVERSION	0x0001		// high byte is major version, low byte is minor version

// (libvfs has none of these from svn r589 until the VFS serves files again)
extern int vfs_mkdir(const char *path);
extern int vfs_delete(const char *path);
extern int vfs_rename(const char *path1, const char *path2);
extern int vfs_list(const char *path, char *listing, int maxlength);
extern int vfs_create(const char *path);

extern int vfs_read(const char *path, void *data, int offset, int length);
extern int vfs_write(const char *path, const void *data, int offset, int length);

thread_num get_vfs(void);

// What a disk driver asks the VFS to look for a file system with
typedef struct
{
	thread_num device_handler;
	u32 did;
	u8 ownfs;
} drivereg_request;

typedef struct
{
	thread_num handler;
	u32 did;
} device_details_t;

// A request the VFS passes on to a file system
typedef struct
{
	enum { READ, WRITE, LIST, DELETE, RENAME, MKDIR } type;
	thread_num handler;
	u64 offset;			// the offset into the file to act upon (ignored for LIST, DELETE, and RENAME)
	u64 length;			// the length of the act for READ/WRITE, the maximum directory listing length for LIST (ignored for DELETE and RENAME)
} vfs_fs_request;

#endif
