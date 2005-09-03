// This is the kernel shared page: a copy of the kernel's include/shared.h
#ifndef user_shared_h
#define user_shared_h

#include "time.h"

struct shared_page {
	time_t time;
	time_t boot_time;

	size_t mem_total;
	size_t mem_used;
	size_t process_count;
	
	u8 last_irq;
};

#define shared_page ((const struct shared_page *) 0xFF000000)

#endif
