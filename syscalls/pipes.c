/* Pipes. They're in this program's memory: what it starts asks it to read and write them (see
 * extra/child_files.h) */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "files.h"

#define SIZE 65536

struct pipe {
	pthread_mutex_t lock;
	pthread_cond_t changed;
	bool open[2]; /* the reader, and the writer */
	size_t at, length; /* what's in it */
	char data[SIZE];
};

struct pipe *pipe_new(void)
{
	struct pipe *p = malloc(sizeof(*p));
	if (p == NULL)
		return NULL;
	pthread_mutex_init(&p->lock, NULL);
	pthread_cond_init(&p->changed, NULL);
	p->open[0] = p->open[1] = true;
	p->at = p->length = 0;
	return p;
}

void pipe_close(struct pipe *p, bool writer)
{
	pthread_mutex_lock(&p->lock);
	p->open[writer] = false;
	const bool gone = !p->open[!writer];
	pthread_cond_broadcast(&p->changed);
	pthread_mutex_unlock(&p->lock);
	if (gone)
		free(p);
}

int pipe_read(struct pipe *p, void *to, size_t max)
{
	pthread_mutex_lock(&p->lock);
	while (p->length == 0 && p->open[1] && max > 0)
		pthread_cond_wait(&p->changed, &p->lock);
	const size_t count = (max < p->length) ? max : p->length;
	const size_t first = (count < SIZE - p->at) ? count : SIZE - p->at; /* (it goes around) */
	memcpy(to, p->data + p->at, first);
	memcpy((char *)to + first, p->data, count - first);
	p->at = (p->at + count) % SIZE;
	p->length -= count;
	if (count > 0)
		pthread_cond_broadcast(&p->changed);
	pthread_mutex_unlock(&p->lock);
	return count;
}

int pipe_write(struct pipe *p, const void *from, size_t count)
{
	size_t done = 0;
	pthread_mutex_lock(&p->lock);
	while (done < count) {
		/* (a small write isn't mixed with another's) */
		const size_t left = count - done, needs = (left <= PIPE_BUF) ? left : 1;
		while (SIZE - p->length < needs && p->open[0])
			pthread_cond_wait(&p->changed, &p->lock);
		if (!p->open[0])
			break;
		const size_t end = (p->at + p->length) % SIZE;
		size_t part = SIZE - p->length;
		part = (part < left) ? part : left;
		part = (part < SIZE - end) ? part : SIZE - end;
		memcpy(p->data + end, (const char *)from + done, part);
		p->length += part;
		done += part;
		pthread_cond_broadcast(&p->changed);
	}
	pthread_mutex_unlock(&p->lock);
	return (done > 0 || count == 0) ? (int)done : -EPIPE;
}
