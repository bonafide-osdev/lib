// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _SYS_SOCKET_H
#define _SYS_SOCKET_H

#include <sys/types.h>

// Sockets, which are in libudp. TCP (SOCK_STREAM) and UDP (SOCK_DGRAM), with IPv4. A program that uses
// them has to have called auth_init_connect (see auth/auth.h)

#ifdef __cplusplus
extern "C" {
#endif

typedef __socklen_t socklen_t;
typedef __sa_family_t sa_family_t;

struct sockaddr {
	sa_family_t sa_family;
	char sa_data[15];
};

struct sockaddr_storage {
	sa_family_t ss_family;
	char ss_data[31];
};

#define AF_UNSPEC 0
#define AF_UNIX 1 // (there aren't any yet: see sys/un.h)
#define AF_INET 2
#define PF_UNSPEC AF_UNSPEC
#define PF_UNIX AF_UNIX
#define PF_INET AF_INET

#define SOCK_STREAM 1
#define SOCK_DGRAM 2

#define SOL_SOCKET 0xFFFF
#define SO_REUSEADDR 0x0004 // (this doesn't have to be set: old connections don't keep a port)
#define SO_KEEPALIVE 0x0008 // (nothing uses it yet)
#define SO_BROADCAST 0x0020 // (nor this)
#define SO_SNDTIMEO 0x1005
#define SO_RCVTIMEO 0x1006
#define SO_ERROR 0x1007
#define SO_TYPE 0x1008

#define SOMAXCONN 64

#define MSG_DONTWAIT 0x40
#define MSG_WAITALL 0x100
#define MSG_NOSIGNAL 0x4000 // (there never is one)

#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2

int socket(int family, int type, int protocol);
int bind(int fd, const struct sockaddr *address, socklen_t length);
int connect(int fd, const struct sockaddr *address, socklen_t length);
int listen(int fd, int backlog);
int accept(int fd, struct sockaddr *address, socklen_t *length);
ssize_t send(int fd, const void *data, size_t length, int flags);
ssize_t sendto(int fd, const void *data, size_t length, int flags, const struct sockaddr *to, socklen_t to_length);
ssize_t recv(int fd, void *to, size_t max, int flags);
ssize_t recvfrom(int fd, void *to, size_t max, int flags, struct sockaddr *from, socklen_t *from_length);
int shutdown(int fd, int how);
int getsockname(int fd, struct sockaddr *address, socklen_t *length);
int getpeername(int fd, struct sockaddr *address, socklen_t *length);
int getsockopt(int fd, int level, int option, void *value, socklen_t *length);
int setsockopt(int fd, int level, int option, const void *value, socklen_t length);

#ifdef __cplusplus
};
#endif

#endif
