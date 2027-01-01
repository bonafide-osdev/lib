//              ---- syscalls.c ----
// this source code (making up part of libbfos)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// lets see, what system calls do we need ?

// pointer syscall(int id, pointer a, pointer b, pointer c, pointer d);
// well we better get ourselfs some memory
// so we will have block allocator, to grab blocks of memory
// people better give us sizes of 4meg multiples
#include "sys/os.h"

// (the call's number is part of the interrupt's. ebx isn't used, as position
// independent code needs it)
#define CALL(S, A, B, C, D, E) ({ \
		pointer result; \
		__asm__ volatile("int %1" : "=a"(result) : "i"(0x40 + S), "a"((pointer)(A)), \
			"S"((pointer)(B)), "c"((pointer)(C)), "d"((pointer)(D)), "D"((pointer)(E)) : "memory"); \
		result; \
	})
#define syscall5(S, A, B, C, D, E, T) return (T)CALL(S, A, B, C, D, E)
#define syscall_cap(S, A, B, C) return (cap_id){ .id = (u32)CALL(S, A, B, C, 0, 0) }
#define syscall(S, A, B, C, D, T) syscall5(S, A, B, C, D, 0, T)

void *balloc(size_t size){
	syscall(0, size , 0 , 0 , 0 , void *);
}

// now we might wanna give some memory back
bool bunalloc(pointer address,size_t size){
	syscall(1 , address, size , 0 , 0 , bool );
}

// what about if we want some specific memory
// (0 if something else has it)
// you can use bunalloc to release this
void *palloc(pointer address, size_t size){
	syscall( 2 , address , size , 0 , 0 , void * );
}

void *palloc_combining(pointer address, size_t size){
	syscall( 2 , address , size , true , 0 , void * );
}


// Maps physical mem at src to dest
bool virt_copy(pointer src, pointer dest, size_t size){
	syscall( 3 , src , dest , size , 0 , bool );
}

// Find out the name of a multiboot module
bool get_module_name(u32 index, char * name, size_t name_length, size_t * module_size){
	syscall( 4 , index , name , name_length , module_size , bool );
}

// Map a module in - address must be page-aligned
bool map_module(u32 index, void * address, size_t size){
	syscall( 5 , index , address , size , 0 , bool );
}

// now, lets see, how do we get caps ?
// well we have to have some caps to start with, otherwise we are completely isolated
// but we can get other caps from our friends
// but our friend has to create us caps, by getting the thing we wanna talk to, to give it a cap
// first we need to create a cap
// (IPC_CAP makes it one for messages. if cap is 0 our friend is ourself, on MM)
// fills in caps, a cap_id[2] , the first part is our capid, and the other is our friends id for it
bool create_cap(cap_id cap, cap_id *caps){
	syscall( 6 , cap.id , caps , IPC_CAP , 0, bool );
}
// now what if we dont want our cap anymore,
// this will shutdown a cap,
// the follow is ipc_cap specific (anything else will shutdown gracefully)
// the other end can find out when the run a ANY cap recv
// it will pick this cap, with a size of 0
// or when they try to recv from this cap, they will get 0, with error as CAP_DEAD
bool cap_destroy(cap_id cap){
	syscall( 8 , cap.id , 0 , 0 , 0 , bool );
}

// now, about communicating with others
// first we need to say something to them
// this needs to be a short message, we dont wanna go hammering the system (max 4 or 8kb)
// we can give some of our caps (transfer, an array of transfer_max of them) to
// them with it, once we have cloned ones: they aren't ours after it. (transfer
// can be NULL, with a transfer_max of 0)
bool ipc_reply(cap_id cap, void *message, size_t size, cap_id *transfer, size_t transfer_max){
	syscall5( 9 , cap.id , message , size , transfer , transfer_max , bool );
}

// now we wanna grab a message
// set cap->id = 0 to get ANY message (and it says who it was from)
// what there isn't room for is for the next ipc_recv
// any caps that came with it go in transfer, which is filled up with 0s. once all
// of the message is received, caps that there wasn't room for are destroyed
size_t ipc_recv(cap_id *cap, void *message, size_t size, cap_id *transfer, size_t transfer_max, bool block){
	syscall5( 10 , cap , message , (size << 1) + block , transfer , transfer_max , size_t );
}

// now we have determined that async normally turns into sync anyways
// so lets combind them
// message (and transfer) gets overwriten with the incoming data, return 0 on error
size_t ipc_send(cap_id cap, void *message, size_t size, cap_id *transfer, size_t transfer_max){
	syscall5( 11 , cap.id , message , size , transfer , transfer_max , size_t );
}

// create a memory mapped area of memory between 2 processes: us, and the one that
// cap is for. ipmm_details says where it is. (size can be up to 4 megs)
// caps gets 2 cap_ids: ours, then theirs, as create_cap's does
bool ipmm_create( cap_id cap , cap_id *caps , size_t size ){
	syscall( 12 , cap.id , caps , size , 0 , bool );
}

bool ipmm_details( cap_id cap , pointer *addr , size_t *size, bool *endian ){
	syscall( 13 , cap.id , addr , size , endian , bool );
}

bool ipmm_update( cap_id cap ){
	syscall( 14 , cap.id , 0 , 0 , 0 , bool );
}

// now, about processes
// lets create ourselfs our another thread
// start (eip) and stack (esp) need to be supplied
// returns a cap_id, so you can control the thread (sleep,wake,kill)
cap_id thread_create(pointer start, pointer stack){
	syscall_cap( 16 , start , stack , 0 );
}

// the cap that we have for this thread
cap_id thread_selfid(void){
	syscall_cap( 15 , 0 , 0 , 0 );
}

// now to force a pause
bool thread_pause(cap_id cap){
	syscall( 17 , cap.id , 0 , 0 , 0 , bool );
}
// force resume
bool thread_resume(cap_id cap){
	syscall( 18 , cap.id , 0 , 0 , 0 , bool );
}

// put myself to sleep
// for time msec's
bool thread_sleep(u32 stime){
	syscall( 19 , stime , 0 , 0 , 0 , bool );
}

bool thread_destroy_self(void){
	syscall( 20 , 0 , 0 , 0 , 0 , bool );
}

bool thread_destroy( cap_id cap ){
	syscall( 21 , cap.id , 0 , 0 , 0 , bool );
}

// give up for a bit
bool yield(void){
	syscall ( 22 , 0 , 0 , 0 , 0 , bool );
}

// now if we are something like elfload
// we need to create processes
// force_local is for things like devmgr (for creating drivers)
cap_id create_process(bool force_local , char *machine_type , size_t size){
	syscall_cap( 23 , force_local , machine_type , size );
}

// well now we need to map in memory to them
// so lets see
// map an address from our range to thiers
// start = remote address
// local = our start address
// size = len
bool process_map(cap_id cap, pointer start, pointer local, size_t size){
	syscall( 24 , cap.id , start , local , size , bool );
}

// the same, but it can't write to them, and can run what's there. (process_map needs memory for the copies that it could need, and
// this doesn't. NPM still copies them)
bool process_map_read_only(cap_id cap, pointer start, pointer local, size_t size){
	syscall5( 24 , cap.id , start , local , size , 1 , bool );
}

// now we need to be able to start the remote process
// to do that we need to be able to create threads in thier address space
// same as create_process, but runs remotely
bool process_thread_create(cap_id cap, pointer start, pointer stack){
	syscall( 25 , cap.id , start , stack , 0 , bool );
}

bool process_allow(cap_id cap, u32 rights){
	syscall( 43 , cap.id , rights , 0 , 0 , bool );
}

// right so that covers most things, what else ?

// hrm ioports
// grab a range of ioports
bool grab_ioports(u16 port, size_t size){
	syscall( 26 , port , size , 0 , 0 , bool );
}
// and now release it
bool release_ioports(u16 port, size_t size){
	syscall( 27 , port , size , 0 , 0 , bool );
}
// and least we forget
// wait for an irq
bool wait_irq(u8 irq){
	syscall( 28 , irq , 0 , 0 , 0 , bool );
}

// what a device has to write to cause one
bool irq_message(u8 irq, struct irq_msg *message){
	syscall( 42 , irq , message , 0 , 0 , bool );
}

// random numbers, which are 256 bytes at a time at most
static bool random_some(void *to, size_t size){
	syscall( 44 , to , size , 0 , 0 , bool );
}

bool random_bytes(void *to, size_t size){
	for(size_t at = 0; at < size; at += 256){
		if(!random_some((char *)to + at, (size - at < 256) ? size - at : 256)){
			return false;
		}
	}
	return true;
}

// get the current time, in 100ths of a second since the start of the year 0
bool get_time(u64 *time){
	syscall( 29 , time , 0 , 0 , 0 , bool );
}

// say what this process is, for when the kernel prints that. it goes in the
// registers, 4 bytes in each
void set_description(const char *description){
	union {
		u32 regs[4];
		char str[16];
	} d = { .regs = { 0 } };
	for(int i = 0; i < 16 && description[i] != '\0'; i++){
		d.str[i] = description[i];
	}
	pointer result;
	__asm__ volatile("int %1" : "=a"(result) : "i"(0x40 + 30), "a"((pointer)d.regs[0]),
		"S"((pointer)d.regs[1]), "c"((pointer)d.regs[2]), "d"((pointer)d.regs[3]));
}

// each thread has a pointer of its own
bool set_thread_data(void *data){
	syscall( 31 , data , 0 , 0 , 0 , bool );
}

void *get_thread_data(void){
	syscall( 32 , 0 , 0 , 0 , 0 , void * );
}

bool debug_char(char c){
	syscall( 33 , (u8)c , 0 , 0 , 0 , bool );
}

// these are for the one program that connects the kernel to other machines (cluster)
cap_id net_connect(void){
	syscall_cap( 34 , 0 , 0 , 0 );
}

cap_id net_machine_up(u32 machine, u32 id, u32 our_id){
	syscall_cap( 35 , machine , id , our_id );
}

bool net_machine_gone(u32 machine){
	syscall( 36 , machine , 0 , 0 , 0 , bool );
}

bool net_recv(u32 machine, const void *data, size_t size){
	syscall( 37 , machine , data , size , 0 , bool );
}

bool process_destroy(cap_id cap){
	syscall( 38 , cap.id , 0 , 0 , 0 , bool );
}

size_t memory_unused(void){
	syscall( 41 , 0 , 0 , 0 , 0 , size_t );
}

static bool exit_process(void){
	syscall( 39 , 0 , 0 , 0 , 0 , bool );
}

void process_exit(void){
	while(1) exit_process();
}

u32 process_move(cap_id cap, u32 machine){
	syscall( 40 , cap.id , machine , 0 , 0 , u32 );
}
