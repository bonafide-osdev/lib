// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _NET_CLUSTER_H
#define _NET_CLUSTER_H

#include "sys/cap.h"
#include "net/net.h"

// The other machines that run BFOS on our networks, which "cluster" knows

#define CLUSTER_MACHINE 0xC105
#define CLUSTER_OFFER 0xC10F
#define CLUSTER_CLIENT 0xC1C1
#define CLUSTER_CONNECT 0xC10C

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
	u32 host; // what our kernel calls it, to start programs on it (0: it can't). See loader/start.h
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

// Once a program has a cap to one on another machine, it's the same as any other. These are how
// to get the first one. (Only NPM can have them)

#define CLUSTER_NAME_MAX 32

// (CLUSTER_OFFER) a program says that any other, on any machine, can ask for it by this name.
// cluster sends it back, with ok
// (CLUSTER_CONNECT) a program asks for one that has this name on a machine. cluster sends it back:
// if ok is set, there's a cap with it
typedef struct cluster_name_s {
	net_packet header;
	u32 machine; // its id. (CLUSTER_OFFER: this isn't used)
	u32 uid; // the program's own, for when there's an answer
	u32 ok;
	char name[CLUSTER_NAME_MAX]; // (it's ended by a 0)
} cluster_name;

// (CLUSTER_CLIENT) cluster gives a program that offered itself a new cap for someone who asked, which
// comes with this
typedef struct cluster_client_s {
	net_packet header;
	u32 machine; // where they were then
} cluster_client;

#endif
