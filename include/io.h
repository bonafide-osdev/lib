#ifndef kernel_io_h
#define kernel_io_h

#include "types.h"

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

#define outb(p, d)	outportb(p, d)
#define outw(p, d)	outportw(p, d)
#define outl(p, d)	outportl(p, d)

#define inb(p)		inportb(p)
#define inw(p)		inportw(p)
#define inl(p)		inportl(p)

#endif
