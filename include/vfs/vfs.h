#ifndef vfs_h
#define vfs_h

// libvfs: asking the VFS for files (paths start with their mount point, :name:)

#define VFS_VERSION	"0.1 : Dragon88"
#define VFS_IVERSION	0x0001		// high byte is major version, low byte is minor version

extern int vfs_mkdir(const char *path);
extern int vfs_delete(const char *path);
extern int vfs_rename(const char *path1, const char *path2);
extern int vfs_list(const char *path, char *listing, int maxlength);
extern int vfs_create(const char *path);

extern int vfs_read(const char *path, void *data, int offset, int length);
extern int vfs_write(const char *path, const void *data, int offset, int length);

#endif
