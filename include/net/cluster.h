#ifndef _NET_CLUSTER_H
#define _NET_CLUSTER_H

#include "net/net.h"

// The other machines that run BFOS on our networks, which "cluster" knows

#define CLUSTER_MACHINE 0xC105

#define CLUSTER_NOBODY 0xFFFFFFFF // (neither this nor 0 is a machine's id)

typedef enum {
	cluster_us = 1,
	cluster_new, // we've only just heard from it
	cluster_here,
	cluster_quiet, // it hasn't said anything for a while. (If that lasts, it's forgotten)
} cluster_state;

typedef enum {
	cluster_x86 = 1,
	cluster_amd64,
} cluster_arch;

#ifdef __x86_64__
#define CLUSTER_ARCH_OURS cluster_amd64
#else
#define CLUSTER_ARCH_OURS cluster_x86
#endif

typedef struct cluster_machine_s {
	u32 id; // (it has a new one each time that it starts)
	u32 ip;
	u32 state; // cluster_state
	u32 arch; // cluster_arch
	u32 silence; // how long since it last said something, in 100ths of a second
} cluster_machine;

// (CLUSTER_MACHINE) a program asks about one of them
typedef struct cluster_ask_s {
	net_packet header;
	u32 which; // from 0, which is this one
} cluster_ask;

// and the answer
typedef struct cluster_answer_s {
	net_packet header;
	u32 which;
	u32 ok; // (0: there isn't one)
	cluster_machine machine;
} cluster_answer;

#endif
