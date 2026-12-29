// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _NETINET_IN_H
#define _NETINET_IN_H

#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <machine/endian.h>

#ifndef htons
#define htons(X) __htons(X)
#define ntohs(X) __ntohs(X)
#define htonl(X) __htonl(X)
#define ntohl(X) __ntohl(X)
#endif

typedef uint16_t in_port_t;

// (all of these have the biggest byte first)
struct in_addr {
	in_addr_t s_addr;
};

struct sockaddr_in {
	sa_family_t sin_family; // AF_INET
	in_port_t sin_port;
	struct in_addr sin_addr;
	char sin_zero[8];
};

#define INADDR_ANY ((in_addr_t)0)
#define INADDR_LOOPBACK ((in_addr_t)0x7F000001)
#define INADDR_BROADCAST ((in_addr_t)0xFFFFFFFF)
#define INADDR_NONE ((in_addr_t)0xFFFFFFFF)
#define INET_ADDRSTRLEN 16

#define IPPROTO_IP 0
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17

#endif
