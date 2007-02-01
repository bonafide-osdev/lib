#ifndef kernel_io_h
#define kernel_io_h

#include "sys/types.h"

// Some I/O functions

static inline void outportb(u16 port ,u8 data) {
	__asm__ volatile("outb %%al, %%dx" : : "d"(port), "a"(data));
}

static inline void outportw(u16 port ,u16 data) {
	__asm__ volatile("outw %%ax, %%dx" : : "d"(port), "a"(data));
}

static inline void outportl(u16 port ,u32 data) {
	__asm__ volatile("outl %%eax, %%dx" : : "d"(port), "a"(data));
}

static inline u8 inportb(u16 port) {
	u8 result;
	__asm__ volatile("inb %%dx, %%al" : "=a"(result) : "d"(port));
	return result;
}

static inline u16 inportw(u16 port) {
	u16 result;
	__asm__ volatile("inw %%dx, %%ax" : "=a"(result) : "d"(port));
	return result;
}

static inline u32 inportl(u16 port) {
	u32 result;
	__asm__ volatile("inl %%dx, %%eax" : "=a"(result) : "d"(port));
	return result;
}

static inline void outportbs(u16 port, const u8 *data)
{
	for (; *data != 0x00; data++)
	{
		outportb(port, *data);
	}
}

static inline void outportws(u16 port, const u16 *data)
{
	for (; *data != 0x0000; data++)
	{
		outportw(port, *data);
	}
}

static inline void outportls(u16 port, const u32 *data)
{
	for (; *data != 0x00000000; data++)
	{
		outportl(port, *data);
	}
}

#define outb(p, d)	outportb(p, d)
#define outw(p, d)	outportw(p, d)
#define outl(p, d)	outportl(p, d)

#define outbs(p, d)	outportbs(p, d)
#define outws(p, d)	outportws(p, d)
#define outls(p, d)	outportls(p, d)

#define inb(p)		inportb(p)
#define inw(p)		inportw(p)
#define inl(p)		inportl(p)

#endif
