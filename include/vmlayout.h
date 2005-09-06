// The memory the DMA driver uses. The kernel's include/arch/x86/dma.h has a
// copy: keep the two the same

#ifndef user_vmlayout_h
#define user_vmlayout_h

// DMA starts at physical 3 * 64KB
#define PHYS_DMA_AREA 0x30000
// Reserve 128KB (enough for 2 DMA regions)
#define DMA_SIZE 0x20000

#endif
