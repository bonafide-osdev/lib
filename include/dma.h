// This is the API to talk to the DMA server

#ifndef user_dma_h
#define user_dma_h

#include "types.h"

// This is the structure that holds all the DMA information
typedef struct {
	void * buffer;
	size_t size;
	u8 region;
} dma_area;

// Reserve "size" bytes of RAM for DMA transfers.
// After a = create_dma_area(size), you can access the buffer at a.buffer.
// The maximum size is 64KB.
dma_area create_dma_area(size_t size);

// Start a DMA transfer using the buffer in a.
// You specify the channel, mode and size (which can't be more
// than the size of the buffer as set in create_dma_area).
// Returns true if it succeeded and false if it failed.
bool start_dma(dma_area a, u8 channel, u8 mode, size_t size);

// Pause the DMA transfer.
void pause_dma(dma_area a);

// Resume the DMA transfer.
void resume_dma(dma_area a);

// Stop the DMA transfer completely.
void stop_dma(dma_area a);

// Returns true if there is a DMA transfer going on, false otherwise.
bool is_dma_finished(dma_area a);

// Wait for the DMA transfer to finish
void wait_for_dma(dma_area a);

// Destroys the area and frees the buffer.
// Call this once you've finished DMA transfers, because there are a
// limited amount (currently 2) of buffers that the DMA server can give out.
void destroy_dma_area(dma_area a);

#endif
