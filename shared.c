// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// Memory for a window's pixels to go through, so that they don't have to be in messages (see graphics/engine.h)

#include "graphics/engine.h"
#include "sys/os.h"

// NPM can move a program to another machine, but not once it has shared memory. Other kernels can't anyway
static bool can_move(void){
	const u32 nowhere = 0xFFFFFFFF; // (no machine's called this)
	return process_move((cap_id){ 0 }, nowhere) != MOVE_FAILED;
}

const u8 *graphics_share(cap_id with, cap_id *cap){
	cap_id caps[2] = { { 0 }, { 0 } }; // (ours, and theirs)
	graphics_shared answer = { .header = { GRAPHICS_SHARED, sizeof(answer) - sizeof(graphics_packet) } };
	pointer address = 0;
	size_t size = 0;
	bool endian;
	if(!can_move() && ipmm_create(with, caps, GRAPHICS_SLOT_SIZE * GRAPHICS_SLOTS)){
		if(ipmm_details(caps[0], &address, &size, &endian) && size >= GRAPHICS_SLOT_SIZE * GRAPHICS_SLOTS){
			answer.cap = caps[1];
		}else{
			cap_destroy(caps[0]);
			address = 0;
		}
	}
	*cap = caps[0];
	if(!ipc_reply(with, &answer, sizeof(answer), NULL, 0) && address != 0){
		cap_destroy(caps[0]);
		address = 0;
	}
	return (const u8 *)address;
}

u8 *graphics_shared_memory(const graphics_shared *answer){
	pointer address = 0;
	size_t size = 0;
	bool endian;
	if(answer->cap.id == 0 || !ipmm_details(answer->cap, &address, &size, &endian) || size < GRAPHICS_SLOT_SIZE * GRAPHICS_SLOTS){
		return NULL;
	}
	return (u8 *)address;
}
