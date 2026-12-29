// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _NET_PING_H
#define _NET_PING_H

#include "net/net.h"
#include "net/udp.h"

// Pings, for programs

#define NET_PING 0x0DB6
#define NET_PING_MAX 8192 // the most data in one

typedef struct net_ping_ask_s {
	net_packet header;
	u32 uid; // comes back with the answer
	u32 ip;
	u32 size; // how much data to send
	u32 wait; // how long to, in 100ths of a second
} net_ping_ask;

// net answers with a net_udp_data, that has one of these as its data. (net_udp_nothing: there was no answer
// in time, and net_udp_refused: something said that it can't get there)
typedef struct net_ping_answer_s {
	u64 cycles; // how long it took, by the processor's counter (rdtsc)
	u32 ttl; // the answer's
	u32 pad;
} net_ping_answer;

// (libudp) Send one, and wait for the answer. Returns a net_udp_status
int net_ping(u32 ip, u32 size, u32 wait, net_ping_answer *answer);

#endif
