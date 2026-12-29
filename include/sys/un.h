// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _SYS_UN_H
#define _SYS_UN_H

// Sockets that only this machine's programs can use, which are called something in a file system. There aren't any
// yet: socket(AF_UNIX) says so (EAFNOSUPPORT). This is for programs that only use them if they work

#include <sys/socket.h>

struct sockaddr_un {
	sa_family_t sun_family; // AF_UNIX
	char sun_path[108];
};

#endif
