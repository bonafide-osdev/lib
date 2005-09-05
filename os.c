#include "os.h"
#include "types.h"
#include "malloc.h"

void yield(void)
{
	__asm__ volatile("int $0x30" :: "a"(0) : "memory");
}

void thread_sleep(u32 n) {
	__asm__ volatile("int $0x30" : : "a"(1), "b"(n) : "memory");
}

void wait_for_irq(int irq)
{
	__asm__ volatile("int $0x30\n" : : "a"(2), "b"(irq) : "memory");
}

void exit_thread_sys(void)
{
	__asm__ volatile("int $0x30" :: "a"(3) : "memory");
	while(1);
}

void exit_process(void) {
	while(1) __asm__ volatile("int $0x30" :: "a"(4) : "memory");
}

void * virt_alloc(size_t size)	{
	void * result;
	
	__asm__ volatile("int $0x31" : "=a"(result) : "a"(0), "b"(size) : "memory");
	
	if (result == (void *)kern_null)
		result = NULL;
	
	return result;
}

void * grab_physical(pointer start, pointer length)
{
	pointer result;
	__asm__ volatile("int $0x31\n" : "=a"(result) : "a"(1), "c"(start), "b"(length) : "memory");
	if (result == kern_null) result = (pointer)NULL;
	return (void *) result;
}

int virt_copy(pointer src, pointer dest, size_t len)
{
	int result;
	__asm__ volatile("int $0x31": "=a"(result) : "a"(2), "c"(src), "d"(dest), "b"(len) : "memory");
	return result;
}

void virt_free(void * p, size_t size) {
	__asm__ volatile("int $0x31" : : "a"(3), "c"(p), "b"(size) : "memory");
}

int send_ipc(struct ipc_mesg *out, struct ipc_mesg *in){
	int result;
	__asm__ volatile("int $0x32": "=a"(result) : "a"(3), "b"(out), "c"(in) : "memory");
	return result;
}

void receive_ipc(struct ipc_mesg *in){
	__asm__ volatile("int $0x32":: "a"(4), "b"(in) : "memory");
}

int reply_ipc(struct ipc_mesg *out){
	int result;
	__asm__ volatile("int $0x32": "=a"(result) : "a"(5), "b"(out) : "memory");
	return result;
}

int post_ipc(pid_t to, u32 message, const void *data, size_t size, void *shared, size_t shared_size){
	struct ipc_mesg out = {
		.to = to,
		.message = message,
		.copy_data = (void *)data, // (only read)
		.copy_length = size,
		.map_data = shared,
		.map_length = shared_size,
	};
	return reply_ipc(&out);
}

struct ipc_mesg *create_mesg(void){
	struct ipc_mesg *ipc = malloc(sizeof(struct ipc_mesg));
	if (ipc != NULL)
		*ipc = (struct ipc_mesg){ .to = INVALID_PID };
	return ipc;
}

void set_ipc_name(const char * name){
	__asm__ volatile("int $0x32":: "a"(1), "b"(name) : "memory");
}

pid_t find_ipc_name(const char * name){
	pid_t result;
	__asm__ volatile("int $0x32": "=a"(result) : "a"(2), "b"(name) : "memory");
	return result;
}

tid_t create_thread_sys(void * initial_eip, void * initial_esp) {
	tid_t result;
	__asm__ volatile("int $0x33" : "=a"(result) :
		"a"(0), "b"(initial_eip), "c"(initial_esp) : "memory");
	return result;
}



void grab_ioports(pointer start, pointer length)
{
	__asm__ volatile("int $0x34\n" : : "a"(0), "b"(start), "c"(length) : "memory");
}

void release_ioports(pointer start, pointer length)
{
	__asm__ volatile("int $0x34\n" :: "a"(1), "b"(start), "c"(length) : "memory");
	return;
}



/*
size_t thread_count(void)
{
	size_t result;
	__asm__ volatile("int $0x3f" : "=a"(result) : : "memory");
	return result;
}

proc_thread_id create_process(section_t * sections, pointer start, unsigned int initial_eax) {
	proc_thread_id result;

	__asm__ volatile("int $0x36" : "=a"(result.pid), "=c"(result.tid) :
		"a"(sections), "c"(start), "d"(initial_eax) : "memory");

	return result;
}
*/
/*
proc_thread_id who_am_i(void) {
	proc_thread_id result;
	
	__asm__ volatile("int $0x3B" : "=a"(result.pid), "=c"(result.tid) : : "memory");
	
	return result;
}

pid_t getpid(void) {
	pid_t pid;
	__asm__ volatile("int $0x3B" : "=a"(pid) :: "ecx", "memory");
	return pid;
}
*/
/*
bool virt_reserve(void * ptr, size_t size) {
	u32 result;

	__asm__ volatile("int $0x4a" : "=a"(result) : "a"(ptr), "c"(size) : "memory");
	return result;
}
*/
/*
int kfork(proc_thread_id * thread) {
	proc_thread_id out;
	int result;

	if (!thread) thread = &out;

	__asm__ volatile("int $0x45" : "=a"(thread->pid), "=c"(thread->tid), "=b"(result) : : "memory");
	return result;
}

*/
/*
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size)
{
	int result;
	
	__asm__ volatile("int $0x48" : "=S"(result), "=D"(*module_size) : 
		"a"(index), "c"(name), "d"(name_length) : "memory");
	
	return (bool)result;
}

bool map_module(u32 index, void * address, size_t size) {
	bool result;
	
	__asm__ volatile("int $0x49" : "=a"(result) : "a"(index), "b"(address), "c"(size) : "memory");
	return result;
}
*/
