// A copy of the kernel's include/vmlayout.h: keep the two the same
// Virtual memory layout

#ifndef kernel_vmlayout_h
#define kernel_vmlayout_h

// The first 4MB are used by the kernel
#define LOW_START 0
#define LOW_END 0x400000

// The beginning of the user-mode process
#define PROCESS_START 0x400000
#define PROCESS_END KERNEL_START

#define KERNEL_START 0xF1000000
#define KERNEL_PROCESS_START KERNEL_START
#define KERNEL_PROCESS_END (KERNEL_PROCESS_START + 0x1000000)
#define KERNEL_GLOBAL_START KERNEL_PROCESS_END
#define KERNEL_GLOBAL_END SHARED_PAGE

#define SHARED_PAGE (PHYS_TABLES - 0x400000)

#define PHYS_TABLES (PAGE_TABLES - 0x400000)
#define PHYS_SIZE (PAGE_TABLES - PHYS_TABLES)

#define PAGE_TABLES (TOP - 0x400000)
#define PAGE_DIRECTORY (TOP - 0x1000)
#define TOP 0x100000000

#if KERNEL_PROCESS_END - KERNEL_PROCESS_START <= 0x800000
#error The per-process VM area is too small!
#endif

#if KERNEL_GLOBAL_END - KERNEL_GLOBAL_START <= 0x1000000
#error The global VM area is too small!
#endif

#define kernel_start 0
#define kernel_end 0x400000

// DMA starts at physical 64KB
// If you change these, recompile the kernel and DMA driver
#define PHYS_DMA_AREA 0x10000
// Reserve 128KB (enough for 2 DMA regions)
#define DMA_SIZE 0x20000

// This is the location of the kernel-mode debugger (in physical memory)
#define KDEBUG_START 0x400000

#endif
