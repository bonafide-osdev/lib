#ifndef _NET_UDP_H
#define _NET_UDP_H

#include "net/net.h"

// UDP for programs, which net does. IP addresses and ports are numbers here: 10.0.2.2 is
// 0x0A000202

#define NET_UDP_OPEN 0x0DB1
#define NET_UDP_CLOSE 0x0DB2
#define NET_UDP_SEND 0x0DB3
#define NET_UDP_RECV 0x0DB4
#define NET_DEVICE_INFO 0x0DB5
#define NET_UDP_PEEK 0x0DB7 // (0x0DB6 is NET_PING)

#define NET_IP_EVERYONE 0xFFFFFFFF // send to this, and it's for everyone on the networks that we're on
#define NET_UDP_MAX 8192 // the most data that a packet can have
#define NET_UDP_WHOLE 1472 // and that isn't split up on the way (if part of one's lost, so is all of it)

typedef enum {
	net_udp_ok = 1,
	net_udp_in_use, // another program has that port
	net_udp_not_yours, // you haven't opened that port
	net_udp_no_way, // no network card has an address, or not one that can get there
	net_udp_nothing, // no packet came in time
	net_udp_error,
	net_udp_refused, // (NET_UDP_RECV) nobody has a port that this sent to: their_ip and their_port
} net_udp_status;

// (NET_UDP_OPEN, NET_UDP_CLOSE, NET_UDP_RECV, NET_UDP_PEEK) what a program asks. net answers with a
// net_udp_data for all but NET_UDP_CLOSE
typedef struct net_udp_ask_s {
	net_packet header;
	u32 uid; // comes back with the answer
	u32 port; // ours (NET_UDP_OPEN: 0 for any that's free)
	u32 wait; // (NET_UDP_RECV) how long for, in 100ths of a second
} net_udp_ask;

// (NET_UDP_SEND) a packet to send, and (all of them) net's answer
typedef struct net_udp_data_s {
	net_packet header;
	u32 uid;
	u32 status; // (from net) net_udp_status
	u32 port; // ours
	u32 their_ip;
	u32 their_port;
	u32 length; // how much data there is (only NET_UDP_RECV's answer has any. NET_UDP_PEEK's is the
		// same as that would be, but without the data, and net still has it)
	u8 data[];
} net_udp_data;

// (NET_DEVICE_INFO) what a network card is doing. A program sends a net_udp_ask, and port is which
// one (from 0). net's answer has this as its data. (net_udp_nothing: there isn't one)
typedef struct net_device_info_s {
	u32 ip; // (0: it hasn't got an address yet)
	u32 netmask;
	u32 gateway; // (0: there isn't one)
	u32 dns;
	u32 link_local; // is it one that we chose, as there's no DHCP server ?
	u8 mac[6];
	u8 pad[2];
} net_device_info;

// These are in libudp, for programs that auth knows (see auth/auth.h).
// (Another thread that's waiting for any message could get the answers to these)

// Get a port (0: any that's free). Returns which it is, or 0 if we can't have it
u16 udp_open(u16 port);
void udp_close(u16 port);
// Send a packet from a port that's ours. (true doesn't mean that it got there)
bool udp_send(u16 port, u32 their_ip, u16 their_port, const void *data, size_t length);
// Get the next packet that came to a port of ours, or wait for one (this long, in 100ths of
// a second). Returns its length (any more than max is lost), -1: there wasn't one, or
// -2: nobody has the port that one of ours went to. their_ip and their_port can be NULL
int udp_recv(u16 port, void *to, size_t max, u32 wait, u32 *their_ip, u16 *their_port);
// Is there one, and who is it from ? (It's still there for udp_recv.) Returns 0 if there is, or the
// same as udp_recv
int udp_peek(u16 port, u32 *their_ip, u16 *their_port);
// Get what a network card is doing (from 0). false: there isn't one
bool net_device(u32 which, net_device_info *info);
// Read an address like "10.0.2.2"
bool udp_address(const char *text, u32 *ip);

#endif
