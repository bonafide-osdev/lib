// A copy of the DMA server's dma.h (its IPC definitions): keep the two the same
// These are the DMA IPC definitions

#ifndef dma_dma_h
#define dma_dma_h

// The different IPC codes
#define DMA_CLIENT_GET_REGION 0
#define DMA_CLIENT_START 1
#define DMA_CLIENT_PAUSE 2
#define DMA_CLIENT_RESUME 3
#define DMA_CLIENT_STOP 4
#define DMA_CLIENT_IS_FINISHED 5
#define DMA_CLIENT_RELEASE_REGION 6

// Sent in response to most things
#define DMA_SERVER_OK 7
#define DMA_SERVER_BAD 8

// Only sent in response to DMA_CLIENT_RELEASE_REGION
#define DMA_SERVER_WAIT 9

// The DMA request region structure
// (it's replied to by a shared memory with the region number or -1)
struct dma_request_region {
	size_t size; // This is the size allocated, the size used is set
				 // for each DMA transfer
};

// The DMA start transfer structure
struct dma_start_transfer {
	u8 region;
	u8 mode;
	u8 channel;
	size_t size;
};

// The DMA pause/resume/stop/is stopped/release structure
struct dma_transfer_info {
	u8 region;
};

// Any of the above structures
union dma_message {
	struct dma_request_region request;
	struct dma_start_transfer start;
	struct dma_transfer_info info;
};

#endif
