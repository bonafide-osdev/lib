// A few types

#ifndef user_types_h
#define user_types_h

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;

typedef u32 pointer;

#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *) 0)
#endif
#endif //def NULL

#ifndef __cplusplus
typedef _Bool bool;
#ifndef WCHAR_DEFINED
typedef __WCHAR_TYPE__ wchar_t;
#define WCHAR_DEFINED
#endif
#endif
#define true ((bool) 1)
#define false ((bool) 0)

// GCC defines these automatically :D
#ifndef __DEFINED_SIZE_T
#define __DEFINED_SIZE_T
typedef __SIZE_TYPE__ size_t;
#endif

#ifndef __DEFINED_PTRDIFF_T
#define __DEFINED_PTRDIFF_T
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#endif

typedef __PTRDIFF_TYPE__ ssize_t;

typedef unsigned int dev_t;
typedef unsigned int ino_t;
typedef int mode_t;
typedef int nlink_t;
typedef int uid_t;
typedef int gid_t;
typedef signed long long off_t;
typedef signed long long time_t;

typedef int pid_t;
typedef int tid_t;

typedef struct size_2ds {
	size_t x;
	size_t y;
} size_2d;

typedef struct size_3ds {
	size_t x;
	size_t y;
	size_t z;
} size_3d;

typedef struct { pid_t pid; tid_t tid; } proc_thread_id;

#define INVALID_PID ((pid_t) -1)
#define INVALID_TID ((tid_t) -1)

#endif
