// The ELF loader's IPC (see elfload)
#ifndef elfload_h
#define elfload_h

#include "os.h"

#define MAX_EXE_SIZE (5 * 1024 * 1024)	/* 5MB for now, increase this when we get exes bigger that 5MB */

#define CODE_ELF_LOAD_IPC 1		/* load via IPC */
#define CODE_ELF_LOAD_VFS 2		/* load via VFS (disk) */

/* IPC responses */
#define CODE_ELF_OK 0			/* Operation sucessful (process created) */
#define CODE_ELF_ACK 1			/* IPC acknowledged */
#define CODE_ELF_BAD 2			/* Bad IPC or image too big */
#define CODE_ELF_FAIL 3			/* Operation failed */
#define CODE_ELF_NI 4			/* Not implemented */


#ifdef __cplusplus
extern "C" {
#endif

int elfload_ipc(const char *image, unsigned int size, thread_num *new_process);
int elfload_disk(const char *fname, thread_num *new_process);

#ifdef __cplusplus
};
#endif

#endif
