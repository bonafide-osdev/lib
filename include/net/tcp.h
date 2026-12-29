// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _NET_TCP_H
#define _NET_TCP_H

#include "net/net.h"

// TCP for programs, which net does. (sys/socket.h is easier, and uses this.) IP addresses and
// ports are numbers here: 10.0.2.2 is 0x0A000202
//
// Each socket is a cap for net of its own (create_cap makes one from any cap for it): so
// it's closed when nobody has that any more. There's one answer for each message (uid says
// which), and they can wait at the same time if one's to read (or accept), one's to write (or
// connect), and one's a net_tcp_info

#define NET_TCP 0x07C9

#define NET_TCP_MAX 4096 // the most data that a message can have (the kernels only keep 16 KB for each cap)

typedef enum {
	net_tcp_connect = 1, // to ip and port
	net_tcp_listen, // on port (0: any that's free), and up to length can wait for net_tcp_accept
	net_tcp_accept, // someone who's connected. They're a new cap (which comes with the answer)
	net_tcp_send, // data. (The answer's length is how much there was room for)
	net_tcp_recv, // up to length of data, or less
	net_tcp_finish, // there's no more to send
	net_tcp_info, // what are the addresses, and what could be done now ?
} net_tcp_what;

typedef enum {
	net_tcp_ok = 1,
	net_tcp_nothing, // not in that time. (A connection's still being made)
	net_tcp_end, // there's no more to receive, or it can't be sent as we've said that there's no more
	net_tcp_refused, // nobody has that port there
	net_tcp_reset, // they gave up on the connection
	net_tcp_lost, // they didn't answer for too long
	net_tcp_in_use, // another program has that port
	net_tcp_no_way, // no network card has an address, or not one that can get there
	net_tcp_unreachable, // no computer has that address, or the network can't get there
	net_tcp_error, // that can't be done with this socket, or there's no memory
} net_tcp_status;

// What a net_tcp_info can say (in ready)
#define NET_TCP_CAN_READ 1 // (or accept, or it's ended)
#define NET_TCP_CAN_WRITE 2
#define NET_TCP_OVER 4 // it's gone: status says why
#define NET_TCP_LISTENS 8

typedef struct net_tcp_message_s {
	net_packet header;
	u32 uid; // comes back with the answer
	u32 what; // net_tcp_what
	u32 status; // (from net) net_tcp_status
	u32 wait; // how long to, in 100ths of a second. (net_tcp_info: until any of what's in ready is true)
	u32 length; // of the data. (Or see above: then there isn't any)
	u32 ip, port; // theirs. (net_tcp_listen: ours)
	u32 our_ip, our_port; // (from net)
	u32 ready; // (net_tcp_info)
	cap_id cap; // (net_tcp_accept) for libudp's own use: whoever gets the answer puts what came with it here
	u8 data[];
} net_tcp_message;

#endif
