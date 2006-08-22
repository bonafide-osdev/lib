// These are the raw interfaces to the system calls.
// You might want to find a higher-level function for some of these:
// - #include "stdlib.h" to get malloc and free instead of balloc and bunalloc.
//   malloc and free should be more efficient and easier to use.
// - #include "threads.h" to get create_thread and exit_thread, which are much
//   nicer than thread_create and thread_destroy_self.

#ifndef user_os_h
#define user_os_h

#include "types.h"
#include "cap.h"

#ifdef __cplusplus
extern "C" {
#endif

// Every program defines this (or main): cstart.c calls it to run the program
void entry(void);

// MM
void *balloc(size_t size);
bool bunalloc(pointer address,size_t size);
void *palloc(pointer address, size_t size);
bool virt_copy(pointer src, pointer dest, size_t size);

// Multiboot
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size);
bool map_module(u32 index, void * address, size_t size);

// CAPS
#define IPC_CAP 3 // what the kernel calls ipc_cap_t
bool create_cap(cap_id cap, cap_id *caps);
cap_id give_cap(cap_id cap, cap_id donation);
bool cap_destroy(cap_id cap);

// IPC
bool ipc_reply(cap_id cap, void *message, size_t size);
size_t ipc_recv(cap_id *cap, void *message, size_t size , bool block);
size_t ipc_send(cap_id cap, void *message, size_t size);

// IPMM
cap_id ipmm_create( cap_id cap , size_t size );
bool ipmm_details( cap_id cap , pointer *addr , size_t *size, bool *endian );
bool ipmm_update( cap_id cap );
bool ipmm_destroy( cap_id cap );

// Threads
cap_id thread_create(pointer start, pointer stack);
bool thread_pause(cap_id cap);
bool thread_resume(cap_id cap);
bool thread_sleep(u32 stime);
bool thread_destroy_self(void);
bool thread_destroy( cap_id cap );
bool yield(void);

// Process
cap_id create_process(bool force_local , char *machine_type , size_t size);
bool process_map(cap_id cap, pointer start, pointer local, size_t size);
bool process_thread_create(cap_id cap, pointer start, pointer stack);

// IO Ports
bool grab_ioports(u16 port, size_t size);
bool release_ioports(u16 port, size_t size);
bool wait_irq(u8 irq);


#ifdef __cplusplus
};

// A simple wrapper around balloc/bunalloc, for when memory must be
// allocated at the start of a block and freed at the end of the block -
// it's no auto_ptr.
template<typename T> class block_ptr {
	private:
		// No reference counting, so a copy constructor is out
		block_ptr(const block_ptr &b) = delete;
		void operator=(const block_ptr &b) = delete;
		
		size_t size;
		T * a;
	public:
		explicit block_ptr(size_t length) : size(length) {
			a = (T *)balloc(length);
		}
		
		~block_ptr() { bunalloc((pointer)a, size); }
		
		bool valid() { return a != NULL; }
		
		T& operator*() const { return *a; }
		T* operator->() const { return a; }
		operator T*() const { return a; }
};

#endif


#endif
