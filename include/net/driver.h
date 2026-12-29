// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _NET_DRIVER_H
#define _NET_DRIVER_H

#include "sys/os.h"
#include "net/net.h"

// For the drivers of network cards

// Give net a packet (NET_PACKET_RECV). There isn't room for many to wait for it, and they can come
// faster than it takes them, so this gives it a little time. The card keeps what comes meanwhile
static inline bool net_give_packet(cap_id net, net_data *packet){
	for(int i = 0; i < 20; i++){
		if(ipc_reply(net, packet, sizeof(*packet) + packet->length, NULL, 0)){
			return true;
		}
		if(i < 10){
			yield();
		}else{
			thread_sleep(1);
		}
	}
	return false;
}

#endif
