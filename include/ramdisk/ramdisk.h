#ifndef ramdisk_h
#define ramdisk_h

#include "types.h"
#include "os.h"
#include "malloc.h"
#include "string.h"

#define CODE_ramdisk_read	0x01
#define CODE_ramdisk_write	0x02
#define CODE_ramdisk_create	0x81
#define CODE_ramdisk_delete	0x82

#define MAX_ramdisk_disks	0x08

typedef struct
{
	u16 blocksize;
	u32 size;	// in blocks
} ramdisk_request_header;

// (static inline: every program that includes this gets its own copy)
static inline void ramdisk_send_request(thread_num target, u32 code, ramdisk_request_header header, const void *data, u32 length)
{
	u8 *packet = (u8*)malloc(sizeof(ramdisk_request_header) + length);
	if (packet == NULL)
	{
		return;
	}
	memcpy(packet, &header, sizeof(ramdisk_request_header));
	memcpy(&packet[sizeof(ramdisk_request_header)], data, length);
	send_ipc(target, code, packet, length + sizeof(ramdisk_request_header), NULL, 0);
	free(packet);
}

#endif
