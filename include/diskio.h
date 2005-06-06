#ifndef user_diskio_h
#define user_diskio_h

#include "os.h"

#ifdef __cplusplus
extern "C" {
#endif

// Wrapper for IPC functions that ask the selected device to read
// (true if it did)
bool disk_read(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects);
bool disk_write(char *buffer, thread_num device_handler, u32 did, unsigned long long sector, u32 numsects);

#ifdef __cplusplus
}
#endif

#endif
