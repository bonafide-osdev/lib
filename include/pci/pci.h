#ifndef pci_h
#define pci_h

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// These are functions to talk to a PCI bus driver.

// Map a BAR into memory. 0-5 are the six BARs, and 6 is the
// expansion ROM BAR.
// "area" must be page-aligned.
// Returns true iff it succeeded.
bool pci_map_memory(thread_num pci, unsigned slot,
	unsigned bar, void * area, size_t size);
	
// Map a BAR into I/O space. Returns 0xFFFF for an invalid
// request, the base address otherwise.
u16 pci_map_io(thread_num pci, unsigned slot,
	unsigned bar, size_t size);
	
// Read a byte, word and long value from a register, respectively
// The result is undefined if this isn't your device or the register
// is out of range.
u8 pci_readb(thread_num pci, unsigned slot, unsigned reg);
u16 pci_readw(thread_num pci, unsigned slot, unsigned reg);
u32 pci_readl(thread_num pci, unsigned slot, unsigned reg);

#ifdef __cplusplus
};
#endif

#endif
