// These are the raw interfaces to the system calls.
// You might want to find a higher-level function for
// some of these (e.g. virt_alloc, virt_free, create_thread_sys)
// Specifically:
// - #include "malloc.h" to get malloc and free instead of virt_alloc and virt_free.
//   malloc and free should be more efficient and easier to use.
//   But you'll need to use virt_alloc and virt_free to allocate shared memory.
// - #include "threads.h" to get create_thread and exit_thread, which are much
//   nicer than create_thread_sys and exit_thread_sys.

#ifndef user_os_h
#define user_os_h

#include "types.h"
#include "section_t.h"

#ifdef __cplusplus
extern "C" {
#endif

//
// Process/thread control
//

// Every program defines this: start.s calls it to run the program
void entry(void);

// Switch tasks
void yield(void);

// Exit the current thread. Once there are no threads left the process will exit.
// If you use create_thread instead of create_thread_sys, use exit_thread instead
// of this or just return from your thread function.
// You can also use exit_thread() to return from the main thread, if you like.
void exit_thread_sys(void) __attribute__((noreturn));

// How many threads in this process?
size_t thread_count(void);

// Create a new process, from the section_t given.
// Also create a new thread with initial EIP start and EAX initial_eax (for
// passing it arguments).
thread_num create_process(section_t * sections, pointer start, unsigned int initial_eax);

// Create a new thread in the current process
// If it fails it returns INVALID_TID
// You should probably use create_thread instead
// (which allocates a stack for you)
tid_t create_thread_sys(void * initial_eip, void * initial_esp);

// Find your own thread number
thread_num who_am_i(void) __attribute__((pure));

// Sleep for n hundredths of a second
void thread_sleep(u32 n);

//
// Virtual memory stuff
//

// Allocate a certain amount of memory. You should probably malloc() instead
// unless you want to do shared memory
// (this always allocates multiples of 1 page).
void * virt_alloc(size_t size);

// Free the memory you allocated
void virt_free(void * p, size_t size);

// Try to mark the given area as allocated. Returns true if it succeeded.
// If it succeeds, you can read/write to that area normally.
bool virt_reserve(void * ptr, size_t size);

//
// IPC
//

// Send an IPC
// data is just *copied* to the receiver. shared_data is *mapped*
// (so if the receiver writes to it, you'll see the changes, and vice versa)
// but you must have allocated it through virt_alloc (well, at the moment
// it just has to be page-aligned)
void send_ipc(thread_num to, u32 code, void * data, size_t size,
	void * shared_data, size_t shared_size);

// Receive an IPC
// The data that goes along with this is stored in (*data) up to a maximum of
// size bytes. It will block until there is an IPC.
void receive_ipc(thread_num * from, u32 * code, void * data, size_t size,
	void * shared_data, size_t shared_size);

// Receive an IPC from a specific thread
void receive_ipc_from(thread_num from, u32 * code, void * data, size_t size,
        void * shared_data, size_t shared_size);

// Receive an IPC with a specific code
void receive_ipc_code(thread_num * from, u32 code, void * data, size_t size,
        void * shared_data, size_t shared_size);
		
// Receive an IPC from a specific thread with a specific code
void receive_ipc_from_code(thread_num from, u32 code, void * data, size_t size,
		void * shared_data, size_t shared_size);

// Set your name for IPC - maximum of 15 bytes currently
void set_ipc_name(const char * name);

// Find another process by name
thread_num find_ipc_name(const char * name);

// Get the name of another process
// size is the length of the parameter name, including the null pointer
// which will go at the end
void get_thread_name(thread_num thread, char * name, size_t size);

//
// Miscellaneous stuff
//

// Wait for an IRQ. The thread will be blocked until
// the IRQ is fired. When you've handled the IRQ,
// call this function again to be blocked again.
// In other words call it in a loop:
// while(1) { wait_for_irq(something); handle irq; }
void wait_for_irq(int irq);

// Ask for some physical memory.
// The memory returned is just like from virt_alloc
// (i.e. virt_free it when you're finished).

// You can't get memory that's allocated (e.g.
// the RAM of other processes) and you can't get memory
// that someone else has already asked for.

void * grab_physical(pointer start, pointer length);

//Ask for some IO ports
void grab_ioports(pointer start, pointer length);

//Return IO ports
void release_ioports(pointer start, pointer length);

// Start the kernel debugger.
// This syscall will be removed eventually.
void enter_kdb(const char * message);

// Reset the CPU
void reset_cpu(void) __attribute__((noreturn));

// Print some memory information
void print_mem_info(void);

// Forks the current thread into a new process.
// In the parent, returns 0 and sets *thread to the child.
// In the child, returns 1 and sets *thread to the parent.
int kfork(thread_num * thread);

// Exits the current process
void exit_process(void) __attribute__((noreturn));

// Maps physical mem at src to dest (len bytes, from page-aligned addresses
// virt_alloc gave): 0 when done, -1 when not
int virt_copy(pointer src, pointer dest, size_t len);

// Find out the name of a multiboot module
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size);

// Map a module in - address must be page-aligned
bool map_module(u32 index, void * address, size_t size);

#ifdef __cplusplus
};

// A simple wrapper around virt_alloc/virt_free, for when memory must be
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
			a = (T *)virt_alloc(length);
		}
		
		~block_ptr() { virt_free((void *)a, size); }
		
		bool valid() { return a != NULL; }
		
		T& operator*() const { return *a; }
		T* operator->() const { return a; }
		operator T*() const { return a; }
};

#endif


#endif
