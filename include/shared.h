// A copy of the kernel's include/shared.h: keep the two the same
// This is the kernel shared page

#ifndef kernel_shared_h
#define kernel_shared_h

#ifndef user_mode
#include "types.h"
#endif

#include "time.h"
#include "vmlayout.h"

struct shared_page {
	time_t time;
	time_t boot_time;

	thread_num current_thread;
	size_t mem_total;
	size_t mem_free;
	size_t context_switches;
	size_t context_switches_temp;
	size_t thread_switches;
	size_t thread_switches_temp;

	size_t process_count;
	size_t thread_count;

	u8 last_irq;
};

#define shared_page ((struct shared_page *) SHARED_PAGE)

#ifndef user_mode
void init_shared(void);
#endif

#endif
