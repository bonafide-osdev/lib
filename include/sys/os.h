// These are the raw interfaces to the system calls.
// You might want to find a higher-level function for some of these:
// - #include "stdlib.h" to get malloc and free instead of balloc and bunalloc.
//   malloc and free should be more efficient and easier to use.
// - #include "threads.h" to get create_thread and exit_thread, which are much
//   nicer than thread_create and thread_destroy_self.

#ifndef user_os_h
#define user_os_h

#include "sys/types.h"
#include "sys/cap.h"

#ifdef __cplusplus
extern "C" {
#endif

// MM
void *balloc(size_t size);
bool bunalloc(pointer address,size_t size);
void *palloc(pointer address, size_t size);
// The same, for a screen's memory: what's written there can wait, and go together with what's next to it. It's a lot faster,
// but it doesn't always get there in order
void *palloc_combining(pointer address, size_t size);
bool virt_copy(pointer src, pointer dest, size_t size);

// Multiboot
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size);
bool map_module(u32 index, void * address, size_t size);

// CAPS
#define IPC_CAP 3 // what the kernel calls ipc_cap_t
bool create_cap(cap_id cap, cap_id *caps);
bool cap_destroy(cap_id cap);

// IPC
bool ipc_reply(cap_id cap, void *message, size_t size, cap_id *transfer, size_t transfer_max);
// (A size of 0 is that the other end's gone. If cap is CAP_ALL, it's set to which, and each is only told once. A
// process's cap has no messages, but that's also how it says that its process has ended)
size_t ipc_recv(cap_id *cap, void *message, size_t size, cap_id *transfer, size_t transfer_max, bool block);
size_t ipc_send(cap_id cap, void *message, size_t size, cap_id *transfer, size_t transfer_max);

// IPMM (cap_destroy is how to stop sharing it)
bool ipmm_create( cap_id cap , cap_id *caps , size_t size );
bool ipmm_details( cap_id cap , pointer *addr , size_t *size, bool *endian );
bool ipmm_update( cap_id cap );

// Threads
cap_id thread_selfid(void);
cap_id thread_create(pointer start, pointer stack);
bool thread_pause(cap_id cap);
bool thread_resume(cap_id cap);
bool thread_sleep(u32 stime);
bool thread_destroy_self(void);
bool thread_destroy( cap_id cap );
bool yield(void);
// A pointer that the kernel keeps for this thread (NULL until it's set)
// create_thread uses it: its threads mustn't change it
bool set_thread_data(void *data);
void *get_thread_data(void);

// Process
// (machine_type is another machine, if force_local isn't set and that's a cluster_machine's host in hex. The
// thread waits for it to answer, here and below)
cap_id create_process(bool force_local , char *machine_type , size_t size);
bool process_map(cap_id cap, pointer start, pointer local, size_t size);
bool process_map_read_only(cap_id cap, pointer start, pointer local, size_t size);
bool process_thread_create(cap_id cap, pointer start, pointer stack);
// Let a process that hasn't started yet do some of these. This one has to be able to do them itself: loader can, and
// allows what the boot loader's list says (see loader.c). Nothing else is allowed any
bool process_allow(cap_id cap, u32 rights);
#define RIGHT_HARDWARE 1 // palloc, the I/O ports, wait_irq and irq_message
#define RIGHT_MODULES 2 // get_module_name and map_module
#define RIGHT_MACHINES 4 // net_connect
// End a process, whatever it's doing, or this one: that's all of its threads
bool process_destroy(cap_id cap);
void process_exit(void) __attribute__((noreturn));
// Move a process, whatever it's doing, to another machine: a cluster_machine's id (see net/cluster.h). If cap's id is
// 0, it's this one. The process can't tell that it's happened, and nor can whatever it's connected to. Only NPM can
u32 process_move(cap_id cap, u32 machine);
#define MOVE_FAILED 0
#define MOVE_DONE 1
#define MOVE_TIED 2 // it's used something that belongs to its machine (MOVE_WHY says what)
#define MOVE_NO_MACHINE 3
#define MOVE_NO_MEMORY 4 // it doesn't have room for it
#define MOVE_BUSY 5 // something else is being moved, or it's waiting for another machine to do something
#define MOVE_SILENT 6 // that machine, or one that it's connected to, isn't answering
#define MOVE_UNLIKE 7 // its processor can't do everything that this one can (or its kernel's different)
#define MOVE_UNREACHABLE 8 // a machine that it's connected to, or that started it, can't talk to that one
#define MOVE_RESULT(MOVED) ((MOVED) & 0xFF) // (one of those)
#define MOVE_WHY(MOVED) ((MOVED) >> 8) // which of these, added together
#define MOVE_TIED_MEMORY 1 // palloc
#define MOVE_TIED_PORTS 2 // grab_ioports
#define MOVE_TIED_IRQ 4 // wait_irq
#define MOVE_TIED_MODULE 8 // map_module
#define MOVE_TIED_NET 16 // net_connect
#define MOVE_TIED_SHARED 32 // ipmm_create, by either process
// Say what this process is, for debugging (up to 16 chars)
void set_description(const char *description);
// Print a character wherever the kernel's debug output goes. (printf is easier)
bool debug_char(char c);

// How many pages (of 4 KB) could still be allocated, by anyone
size_t memory_unused(void);

// IO Ports
bool grab_ioports(u16 port, size_t size);
bool release_ioports(u16 port, size_t size);
bool wait_irq(u8 irq);
// The first 16 are wires. The rest are for devices that write a message to memory instead, and this is what one has
// to write, and where (pci tells them). false: it isn't one of those, or this machine can't do it
#define MESSAGE_IRQ 16 // the first
#define MESSAGE_IRQS 64
struct irq_msg {
	u64 address;
	u32 data;
	u32 zero;
};
bool irq_message(u8 irq, struct irq_msg *message);

// Random numbers that are fit for keys. false: there can't be any yet. (The kernel makes them from when devices interrupt,
// so something has to be using a disk, the network or a keyboard. Or it's the processor's own, if that has them, and then
// they're always ready)
bool random_bytes(void *to, size_t size);

// Time (in 100ths of a second)
bool get_time(u64 *time);

// Other machines. These are for the program that connects the kernel to them ("cluster"), and
// only NPM has them. A machine is any number but 0 and the last two, and has to have a new one
// each time that it's found.
// Get a cap that the kernel's messages for other machines come from: each one is a u32, which is
// the machine, and then what net_recv has to be given there. They all have to get there, in
// order. (0: there's another program that does this, or the kernel can't)
#define NET_MESSAGE_MAX 0x11000 // the most that one can be
cap_id net_connect(void);
// There's a machine that we can talk to now. Returns a cap to the program that calls this there (which has
// to know about us too, before it gets anything from us). 0: it didn't work. id is what every machine calls it (a
// cluster_machine's), and our_id is the same for this one
cap_id net_machine_up(u32 machine, u32 id, u32 our_id);
// It's gone, so every cap that goes there is dead
bool net_machine_gone(u32 machine);
// Something has come from it. false: give up on it, as this can't be done
bool net_recv(u32 machine, const void *data, size_t size);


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
