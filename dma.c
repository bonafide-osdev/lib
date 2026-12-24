#include "string.h"
#include "sys/os.h"
#include "extra/dma.h"

#define MB 0x100000
#define STEP 0x10000

// Is there really memory here ?
static bool works(volatile u8 *p, size_t size){
	for(size_t i = 0; i < size; i += 4096){
		p[i] = 0x5A;
		if(p[i] != 0x5A) return false;
		p[i] = 0xA5;
		if(p[i] != 0xA5) return false;
	}
	return true;
}

static void *find(pointer from, pointer to, size_t size, u32 *physical){
	for(pointer p = from; p + size <= to; p += STEP){
		void *memory = palloc(p, size);
		if(memory == NULL){
			continue; // (something else has it)
		}
		if(works(memory, size)){
			memset(memory, 0, size);
			*physical = p;
			return memory;
		}
		bunalloc((pointer)memory, size);
	}
	return NULL;
}

void *dma_alloc(size_t size, u32 *physical){
	// (ISA devices, such as the floppy, can only use what's below 16 MB)
	void *memory = find(16 * MB, 256 * MB, size, physical);
	return (memory != NULL) ? memory : find(MB, 16 * MB, size, physical);
}
