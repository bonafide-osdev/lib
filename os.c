#include "os.h"
#include "unistd.h"
#include "types.h"
#include "string.h" // for strlen() in enter_kdb()

void yield(void)
{
	__asm__ volatile("int $0x30" : : : "memory");
}

void exit_thread_sys(void)
{
	__asm__ volatile("int $0x3a" : : : "memory");
	while(1);
}

size_t thread_count(void)
{
	size_t result;
	__asm__ volatile("int $0x3f" : "=a"(result) : : "memory");
	return result;
}

thread_num create_process(void * image, size_t size, size_t bss_size, pointer start, pointer esp) {
	thread_num result;

	__asm__ volatile("int $0x36" : "=a"(result.pid), "=c"(result.tid) :
		"a"(image), "c"(size), "d"(bss_size), "b"(start), "S"(esp) : "memory");

	return result;
}

tid_t create_thread_sys(void * initial_eip, void * initial_esp) {
	tid_t result;
	
	__asm__ volatile("int $0x37" : "=a"(result) :
		"a"(initial_eip), "c"(initial_esp) : "memory");

	return result;
}

thread_num who_am_i(void) {
	thread_num result;
	
	__asm__ volatile("int $0x3B" : "=a"(result.pid), "=c"(result.tid) : : "memory");
	
	return result;
}

pid_t getpid(void) {
	pid_t pid;
	__asm__ volatile("int $0x3B" : "=a"(pid) :: "ecx", "memory");
	return pid;
}

void thread_sleep(u32 n) {
	__asm__ volatile("int $0x42" : : "a"(n) : "memory");
}

void * virt_alloc(size_t size)	{
	void * result;
	
	__asm__ volatile("int $0x38" : "=a"(result) : "a"(size) : "memory");
	
	if (result == (void *)kern_null)
		result = NULL;
	
	return result;
}

void virt_free(void * p, size_t size) {
	__asm__ volatile("int $0x39" : : "a"(p), "c"(size) : "memory");
}

void send_ipc(thread_num to, u32 code, void * data, size_t size,
	void * shared_data, size_t shared_size) {
	if (size == 0) data = (void *)0;
	if (shared_size == 0) shared_data = (void *)0;
		
	// Every other register carries an argument, so the shared area goes in
	// %ebx and %ebp, loaded from memory %ebx points at: an operand gcc put
	// relative to %esp would be wrong once %ebp is pushed
	pointer shared[2] = { (pointer)shared_data, shared_size };
	pointer *sp = shared;
	__asm__ volatile("pushl %%ebp\nmovl 4(%%ebx), %%ebp\nmovl (%%ebx), %%ebx\nint $0x31\npopl %%ebp" : "+b"(sp) : "a"(to.pid), "c"(to.tid), "d"(code), "S"(data), "D"(size) : "memory");
}

// (svn r657 takes the thread's pid and tid separately, for ipc.s)
static void receive_ipc_basic(pid_t * pid, tid_t * tid, u32 * code, void * data,
	size_t size, void * shared_data, size_t shared_size) {

	if (size == 0) data = (void *)0;
	if (shared_size == 0) shared_data = (void *)0;

	// The shared area goes in %ebx and %ebp as in send_ipc
	pointer shared[2] = { (pointer)shared_data, shared_size };
	pointer *sp = shared;
	__asm__ volatile("pushl %%ebp\nmovl 4(%%ebx), %%ebp\nmovl (%%ebx), %%ebx\nint $0x32\npopl %%ebp" : "=a"(*pid), "=c"(*tid), "=d"(*code), "+b"(sp) : "a"(*pid), "c"(*tid), "d"(*code), "S"(data), "D"(size) : "memory");
}

void receive_ipc(thread_num * from, u32 * code, void * data, size_t size,
	void * shared_data, size_t shared_size) {
		
	thread_num my_from = { INVALID_PID, INVALID_TID };
	u32 my_code = -1;
	
	if (!from) from = &my_from;
	if (!code) code = &my_code;
	from->pid = INVALID_PID;
	from->tid = INVALID_TID;
	*code = -1;

	receive_ipc_basic(&from->pid, &from->tid, code, data, size, shared_data, shared_size);
}

void receive_ipc_from(thread_num from, u32 * code, void * data, size_t size,
	void * shared_data, size_t shared_size) {

	u32 my_code;
	thread_num t = from;

	if (!code) code = &my_code;
	*code = -1; // any code: the kernel takes *code as a filter
	
	receive_ipc_basic(&t.pid, &t.tid, code, data, size, shared_data, shared_size);
}

void receive_ipc_code(thread_num * from, u32 code, void * data, size_t size,
	void * shared_data, size_t shared_size) {

	thread_num my_from = { INVALID_PID, INVALID_TID };
	if (!from) from = &my_from;
	from->pid = INVALID_PID;
	from->tid = INVALID_TID;
	
	receive_ipc_basic(&from->pid, &from->tid, &code, data, size, shared_data, shared_size);
}

void receive_ipc_from_code(thread_num from, u32 code, void * data, size_t size,
	void * shared_data, size_t shared_size) {

	receive_ipc_basic(&from.pid, &from.tid, &code, data, size, shared_data, shared_size);
}

typedef union {
	struct {
		u32 n1, n2, n3, n4;
	} regs;
	char name[16];
} syscall_ipc_name;

void set_ipc_name(const char * name) {
	syscall_ipc_name un;
	int i;

	for (i = 0; i < 16 && name[i]; i++) un.name[i] = name[i];
	if (i < 16) un.name[i] = 0;
		
	__asm__ volatile("int $0x33" : :
		"a"(un.regs.n1), "b"(un.regs.n2), "c"(un.regs.n3), "d"(un.regs.n4) : "memory");
}

thread_num find_ipc_name(const char * name) {
	syscall_ipc_name un;
	int i;
	thread_num result;

	for (i = 0; i < 16 && name[i]; i++) un.name[i] = name[i];
	if (i < 16) un.name[i] = 0;
		
	__asm__ volatile("int $0x34" : "=a"(result.pid), "=c"(result.tid) :
		"a"(un.regs.n1), "b"(un.regs.n2), "c"(un.regs.n3), "d"(un.regs.n4) : "memory");
	
	return result;
}

void get_thread_name(thread_num thread, char * name, size_t size) {
	syscall_ipc_name un;
	
	if (size == 0) return;

	__asm__ volatile("int $0x41" : 
		"=a"(un.regs.n1), "=b"(un.regs.n2), "=c"(un.regs.n3), "=d"(un.regs.n4) :
		"a"(thread.pid), "c"(thread.tid) : "memory");
	
	if (size <= 16) un.name[size - 1] = 0;
	strcpy(name, un.name);
}	

void wait_for_irq(int irq)
{
	__asm__ volatile("int $0x35\n" : : "a"(irq) : "memory");
}

void * grab_physical(pointer start, pointer length)
{
	pointer result;
	__asm__ volatile("int $0x3C\n" : "=a"(result) : "a"(start), "c"(length) : "memory");
	if (result == kern_null) result = (pointer)NULL;
	return (void *) result;
}

void grab_ioports(pointer start, pointer length)
{
	__asm__ volatile("int $0x3D\n" : : "a"(start), "c"(length) : "memory");
}

void release_ioports(pointer start, pointer length)
{
	__asm__ volatile("int $0x3E\n" :: "a"(start), "c"(length) : "memory");
	return;
}

void enter_kdb(const char * message) 
{
	size_t length = strlen(message) + 1;

	__asm__ volatile("int $0x40\n" :: "a"(message), "c"(length) : "memory");
}

void reset_cpu(void) {
	while(1) __asm__ volatile("int $0x43" : : : "memory");
}

void print_mem_info(void) {
	__asm__ volatile("int $0x44" : : : "memory");
}

int kfork(thread_num * thread) {
	thread_num out;
	int result;

	if (!thread) thread = &out;

	__asm__ volatile("int $0x45" : "=a"(thread->pid), "=c"(thread->tid), "=b"(result) : : "memory");
	return result;
}

void exit_process(void) {
	while(1) __asm__ volatile("int $0x46" : : : "memory");
}

int virt_copy(pointer src, pointer dest, size_t len)
{
	int result;
	__asm__ volatile("int $0x47": "=a"(result) : "a"(src), "b"(dest), "c"(len) : "memory");
	return result;
}

// The name (up to name_length bytes, ended) and size of multiboot module
// index: false when there's no such module. A module that's been loaded or
// mapped has an empty name and size 0.
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size)
{
	syscall_ipc_name iname;
	size_t i;
	u32 result;
	u32 size;
	
	__asm__ volatile("int $0x48" : "=a"(iname.regs.n1), "=b"(iname.regs.n2),
		"=c"(iname.regs.n3), "=d"(iname.regs.n4), "=S"(result),
		"=D"(size) : "a"(index) : "memory");
		
	if (result && module_size)
		*module_size = size;
	if (result && name && name_length > 0) {
		for (i = 0; i < 16 && i < name_length; i++)
			name[i] = iname.name[i];
			
		if (i == name_length) i--;
		name[i] = 0;
	}
	
	return result != 0;
}

// Maps up to size bytes of module index at address (page-aligned, from
// virt_alloc): it's the caller's from then on
bool map_module(u32 index, void * address, size_t size) {
	u32 result;
	
	__asm__ volatile("int $0x49" : "=a"(result) : "a"(index), "b"(address), "c"(size) : "memory");
	return result != 0;
}
