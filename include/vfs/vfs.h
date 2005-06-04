#ifndef vfs_h
#define vfs_h

// libvfs: asking the VFS for files (paths start with their mount point, :name:);
// and the messages the VFS, its file systems and disk drivers send each other
// (they were in uvfs.h)
#include "thing/libthing.h"

#include "types.h"
#include "mimetype/mimetype.h"

#define MAX_PATH	4096

// the new interface (svn r594): codes for messages and answers
#define VFS_base		0x2000
#define VFS_file_open		(VFS_base + 0x1)	// a vfs_file_open, with the name (answered with a vfs_object)
#define VFS_file_read		(VFS_base + 0x2)	// a vfs_file_read
#define VFS_file_size		(VFS_base + 0x3)	// a vfs_file_size (answered with one)

#define VFS_err_base		(VFS_base + 0x100)
#define VFS_err_no_file		(VFS_err_base + 0x1)
#define VFS_err_no_write	(VFS_err_base + 0x2)
#define VFS_err_no_read		(VFS_err_base + 0x3)
#define VFS_err_invalid_path	(VFS_err_base + 0x4)
#define VFS_err_invalid_mp	(VFS_err_base + 0x5)
#define VFS_err_not_mounted	(VFS_err_base + 0x6)
#define VFS_err_invalid_file_handler 	(VFS_err_base + 0x7)
#define VFS_err_file_data_oor	(VFS_err_base + 0x8)

#define VFS_dev_base		(VFS_base + 0x200)
#define VFS_dev_file_op		(VFS_dev_base + 0x1)
#define VFS_dev_add_dev		(VFS_dev_base + 0x10)
#define VFS_dev_remove_dev	(VFS_dev_base + 0x11)
#define VFS_dev_add_fs		(VFS_dev_base + 0x12)
#define VFS_dev_detect_fs	(VFS_dev_base + 0x13)
#define VFS_dev_removed		(VFS_dev_base + 0x14)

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
	enum { OPEN , READ, WRITE, GETFILESZ } type;
	u32 fs_id;	// FS assigned id
	u32 fs_dev_id;  // FS assigned id for the device
	u32 vfs_id;	// VFS assigned id
	mimetype_t mimetype; // mimetype of file (for open request)
	u8 mode;	// RW/RO (for open request)
	u64 offset;	// the offset into the file to start from
	u64 length;	// the length of the act for READ/WRITE or length of file name for OPEN length of file for GETFILESZ
} vfs_fs_file_request;

typedef struct
{
	u16 name_length;
	mimetype_t mimetype;
	u8 mode;
	char filename[];	// name_length characters and a terminator
} vfs_file_open;

typedef struct
{
	u32 vfs_id;
	u64 data_offset;
	u64 data_length;
} vfs_file_read;

typedef struct
{
	u32 vfs_id;
	u64 file_size;
} vfs_file_size;

typedef struct
{
	u32 vfs_id; // id assigned by VFS
	void *data; // data
	u64 data_offset; // where the data starts
	u64 data_length; // how much data we have
	u8 mode; // file mode
} vfs_object;


// Opens file (NULL when it can't, with errno set); free the object when done with it
vfs_object *vfs_open(const char *file, const mimetype_t mimetype, u8 mode);
int vfs_read(vfs_object *vo, void *data, u64 data_offset, u64 data_length);
u64 vfs_get_file_size(vfs_object *vo);	// (u64)-1 when it can't say
void vfs_close(vfs_object *vo);	// frees vo's buffer (vo is the caller's to free)

// A file as a libthing thing (svn r696), which stdio's fopen uses: closing the
// thing closes and frees vo
thing * vfs_to_thing(vfs_object* vo);
vfs_object* thing_to_vfs(thing * t);	// NULL if t isn't one

#endif
