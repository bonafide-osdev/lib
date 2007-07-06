#ifndef _NET_H
#define _NET_H

#include "sys/types.h"

// What every packet that net is sent (or sends) starts with
typedef struct net_s {
	u32 type;
	u32 data_length; // how much there is after this header
} net_packet;

#endif
