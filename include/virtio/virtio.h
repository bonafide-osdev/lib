// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _VIRTIO_H
#define _VIRTIO_H

#include "sys/types.h"
#include "devmgr/devmgr.h"

// For drivers of virtio devices, which virtual machines have. (This is version 1's interface:
// the "legacy" one from before that isn't supported)

#define VIRTIO_VENDOR 0x1AF4

#define VIRTIO_MAX_CAPS 32

// Where some of its registers are
typedef struct virtio_part_s {
	bool found;
	u8 bar;
	u32 offset, length;
} virtio_part;

typedef enum { virtio_waiting, virtio_ready, virtio_failed } virtio_state;

typedef struct virtio_s {
	u32 id; // what devmgr calls it
	u8 irq;
	volatile u8 *config; // the registers that are just for this type of device
	size_t config_length;

	// The rest is for libvirtio
	int step;
	u32 cap, word, caps; // which PCI capability (and part of it) is being read, and how many there've been
	u32 words[5];
	virtio_part parts[4];
	u32 notify_multiplier;
	u32 bar; // which of these is being read
	u32 bars[6];
	volatile u8 *mapped[6];
	volatile u8 *common, *notify, *isr;
} virtio;

// Start finding out about a device. Then give it all that devmgr says about this one,
// until it isn't waiting
bool virtio_find(virtio *v, u32 id);
virtio_state virtio_got_info(virtio *v, const devmgr_device_get_info *ddgi);

// Reset it, and say which features we want. It returns those that it has (which are the ones to
// use), and 0 if it doesn't work: VIRTIO_VERSION_1 is always one of them
#define VIRTIO_VERSION_1 (1ULL << 32)
u64 virtio_reset(virtio *v, u64 features);
// Once its queues are made: it can use them now
void virtio_start(virtio *v);

// A queue of buffers for the device to read or write
typedef struct virtio_queue_s {
	u16 number, size;
	volatile u16 *doorbell; // (to say that there's something new)
	volatile struct virtq_desc *desc;
	volatile struct virtq_avail *avail;
	volatile struct virtq_used *used;
	u16 free_first, free_count; // descriptors that aren't used
	u16 used_next;
} virtio_queue;

typedef struct virtio_buffer_s {
	u32 physical; // (see dma_alloc)
	u32 length;
	bool device_writes; // (these have to be after those that it reads)
} virtio_buffer;

// size is the most descriptors to have (a power of 2. The device can want fewer)
bool virtio_queue_make(virtio *v, virtio_queue *q, u16 number, u16 size);
// Add some buffers that go together. Returns an id for them, or -1: there's no room
int virtio_queue_add(virtio_queue *q, const virtio_buffer *buffers, size_t count);
// Tell the device about what's been added
void virtio_queue_notify(const virtio_queue *q);
// Get the id of some that the device has finished with (-1: there aren't any). length is how much
// it wrote (it can be NULL)
int virtio_queue_take(virtio_queue *q, u32 *length);

// Was an interrupt from this device ? (It has to be asked, or there'll be another)
bool virtio_interrupted(const virtio *v);

#endif
