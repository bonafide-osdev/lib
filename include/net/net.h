#ifndef _NET_H
#define _NET_H

#include "sys/types.h"

// What every packet that net is sent (or sends) starts with
typedef struct net_s {
	u32 type;
	u32 data_length; // how much there is after this header
} net_packet;

#define NET_IDENT_DEVICE 0x91D
#define NET_PACKET_SEND 0x995
#define NET_PACKET_RECV 0x994

// (NET_IDENT_DEVICE) a driver tells net about a network card. net sends it back with
// its id
typedef struct net_ident_s {
	net_packet header;
	u32 netid; // from net
	u32 drivid; // the driver's id for it
	u8 mac[6];
	u8 pad[2];
} net_ident;

// (NET_PACKET_SEND, NET_PACKET_RECV) a packet for a card to send, or that it got. The
// data starts with the ethernet header (and the CRC isn't part of it)
typedef struct net_data_s {
	net_packet header;
	u32 id; // of the card: the driver's to send it, and net's when it's been received
	u32 length;
	u8 data[];
} net_data;

#define NET_MAX_PACKET 1514 // the longest that ethernet can have

#endif
