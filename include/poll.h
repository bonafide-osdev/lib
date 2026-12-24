#ifndef _POLL_H
#define _POLL_H

#ifdef __cplusplus
extern "C" {
#endif

// Wait for sockets. (These are in libudp, and so is select. TCP only, so far)
#define POLLIN 0x0001
#define POLLOUT 0x0004
#define POLLERR 0x0008
#define POLLHUP 0x0010
#define POLLNVAL 0x0020

typedef unsigned int nfds_t;

struct pollfd {
	int fd;
	short events;
	short revents;
};

int poll(struct pollfd *fds, nfds_t count, int ms);

#ifdef __cplusplus
};
#endif

#endif
