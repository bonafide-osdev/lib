// A few types

#ifndef user_types_h
#define user_types_h

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef unsigned long long u64;

typedef signed char s8;
typedef signed short s16;
typedef signed long s32;
typedef signed long long s64;

typedef u32 pointer;
#define kern_null ((pointer) -1)
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *) 0)
#endif

#ifndef __cplusplus
typedef _Bool bool;
#endif
#define true ((bool) 1)
#define false ((bool) 0)

// Compilers disagree on size_t (djgpp's and i686-elf's is unsigned long),
// and it has to be theirs for C++'s operator new
typedef __SIZE_TYPE__ size_t;

typedef signed ptrdiff_t;
typedef unsigned long off_t;

typedef unsigned pid_t;
typedef unsigned tid_t;

typedef struct { pid_t pid; tid_t tid; } thread_num;

#define INVALID_PID ((pid_t) -1)
#define INVALID_TID ((tid_t) -1)

#endif
