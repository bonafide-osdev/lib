// This is a set of functions which talk to the DMA server

#include "dma.h"
#include "dma_ipc.h"
#include "os.h"
#include "locks.h"
#include "diag.h"

static thread_num dma_server(void) {
	static thread_num server = { INVALID_PID, INVALID_TID };
	static lock l = initial_lock;
	
	return find_ipc_threadsafe("dma", &l, &server);
}

dma_area create_dma_area(size_t size) {
	dma_area result;
	struct dma_request_region region;
	u32 code;
	
	if (size > 0x10000) {
		// The other routines check this before sending to the DMA server
		// In particular, start_dma will fail
		result.buffer = NULL;
		result.size = 0;
		result.region = 0;
		return result;
	}
	
	// Allocate virtual memory to map the buffer into
	result.size = size;
	result.buffer = virt_alloc(size);
	if (!result.buffer) {
		result.region = 0;
		return result;
	}
	
	region.size = size;
	
	// Now talk to the server
	send_ipc(dma_server(), DMA_CLIENT_GET_REGION, &region, sizeof(region), NULL, 0);
	
	// If it succeeds result.buffer will contain shared memory from the DMA server
	receive_ipc_from(dma_server(), &code, NULL, 0, result.buffer, size);
	
	if (code == (u32)-1) {
		virt_free(result.buffer, size);
		result.buffer = NULL;
		result.region = 0;
	} else result.region = code;
	
	return result;
}

bool start_dma(dma_area a, u8 channel, u8 mode, size_t size)
{
	if (a.buffer == NULL || size > a.size)
		return false;
	
	struct dma_start_transfer start;
	u32 code;
	
	// Prepare the structure for sending
	start.region = a.region;
	start.channel = channel;
	start.mode = mode;
	start.size = size;
	
	// Now talk to the server
	send_ipc(dma_server(), DMA_CLIENT_START, &start, sizeof(start), NULL, 0);
	receive_ipc_from(dma_server(), &code, NULL, 0, NULL, 0);
	
	// Was it successful?
	return (code == DMA_SERVER_OK);
}

// This helps with pause, resume, stop, is_finished and destroy
static u32 simple_dma_operation(dma_area a, u32 code, const char * error) {
	if (a.buffer == NULL) {
		printf_bochs("DMA client: Tried to %s invalid DMA area\n", error);
		return DMA_SERVER_BAD;
	}
	
	struct dma_transfer_info info;
	u32 ret;
	
	info.region = a.region;
	
	send_ipc(dma_server(), code, &info, sizeof(info), NULL, 0);
	receive_ipc_from(dma_server(), &ret, NULL, 0, NULL, 0);
	return ret;
}

void pause_dma(dma_area a) {
	simple_dma_operation(a, DMA_CLIENT_PAUSE, "pause");
}

void resume_dma(dma_area a) {
	simple_dma_operation(a, DMA_CLIENT_RESUME, "resume");
}

void stop_dma(dma_area a) {
	simple_dma_operation(a, DMA_CLIENT_STOP, "stop");
}

bool is_dma_finished(dma_area a) {
	return simple_dma_operation(a, DMA_CLIENT_IS_FINISHED, "query");
}

void wait_for_dma(dma_area a) {
	while (!is_dma_finished(a)) yield();
	stop_dma(a);
}

void destroy_dma_area(dma_area a) {
	u32 code;
	
	if (a.buffer != NULL) virt_free(a.buffer, a.size);
	
	do {
		code = simple_dma_operation(a, DMA_CLIENT_RELEASE_REGION, "destroy");
		if (code == DMA_SERVER_WAIT)
		{
			printf_bochs("DMA server said to wait. Can't destroy yet\n");
			yield();
		}
	} while (code == DMA_SERVER_WAIT);
}
