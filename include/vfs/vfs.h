#ifndef vfs_h
#define vfs_h

// libvfs: asking the VFS for files (paths start with their mount point, :name:);
// and the messages the VFS, its file systems and disk drivers send each other
// (they were in uvfs.h)

#include "types.h"
#include "mimetype/mimetype.h"

#define MAX_PATH	4096

// the new interface (svn r594): codes for messages and answers
#define VFS_base		0x2000
#define VFS_file_open		(VFS_base + 0x1)	// a vfs_file_open, then the name (answered with a vfs_object)

#define VFS_err_base		(VFS_base + 0x100)
#define VFS_err_no_file		(VFS_err_base + 0x1)
#define VFS_err_no_write	(VFS_err_base + 0x2)
#define VFS_err_no_read		(VFS_err_base + 0x3)
#define VFS_err_invalid_path	(VFS_err_base + 0x4)
#define VFS_err_invalid_mp	(VFS_err_base + 0x5)
#define VFS_err_not_mounted	(VFS_err_base + 0x6)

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

typedef struct
{
	u16 name_length;
	mimetype_t mimetype;
	u8 mode;
	char filename[];	// name_length characters and a terminator
} vfs_file_open;

typedef struct
{
	u32 vfs_id; // id assigned by VFS
	char *data; // data
	u64 data_offset; // where the data starts
	u64 data_length; // how much data we have
	u8 mode; // file mode
} vfs_object;


// Opens file (NULL when it can't, with errno set); free the object when done with it
vfs_object *vfs_open(const char *file, const mimetype_t mimetype, u8 mode);

#endif
