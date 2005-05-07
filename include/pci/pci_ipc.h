#ifndef pci_ipc_h
#define pci_ipc_h

// Low-level IPC structures and codes
struct pci_request {
	unsigned slot;
	
	union {
		struct {
			unsigned reg;
			enum { sbyte, sword, slong } size;
		} read;
	
		struct {
			unsigned bar;
			size_t size;
		} map;
	} all;
};

enum codes { code_read = 123, code_map_io, code_map_mem };

#endif
