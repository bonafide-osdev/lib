//              ---- syscalls.c ----
// this source code (making up part the NPM kernel)
// is copyright 2006 ScottNZ LTD, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

// lets see, what system calls do we need ?

// pointer syscall(int id, pointer a, pointer b, pointer c, pointer d);
// well we better get ourselfs some memory
// so we will have block allocator, to grab blocks of memory
// people better give us sizes of 4meg multiples
#include "os.h"

// (the call's number is part of the interrupt's)
#define syscall(S, A, B, C, D, T) do { \
		pointer result; \
		__asm__ volatile("int %1" : "=a"(result) : "i"(0x30 + S), "a"((pointer)(A)), \
			"b"((pointer)(B)), "c"((pointer)(C)), "d"((pointer)(D)) : "memory"); \
		return (T)result; \
	} while (0)

void *balloc(size_t size){
	syscall(0, size , 0 , 0 , 0 , void *);
}

// now we might wanna give some memory back
bool bunalloc(pointer address,size_t size){
	syscall(1 , address, size , 0 , 0 , bool );
}

// what about if we want some specific memory
// size in pages please
// you can use bunalloc to release this
void *palloc(pointer address, size_t size){
	syscall( 2 , address , size , 0 , 0 , void * );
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
// (IPC_CAP makes it one for messages)
// fills in caps, a cap_id[2] , the first part is our capid, and the other is our friends id for it
bool create_cap(cap_id cap, cap_id *caps){
	syscall( 6 , cap , caps , IPC_CAP , 0, bool );
}
// now we wanna give our caps away (once we have a cloned one)
// cap = recipeant
// donation = what cap to give them
// returns the cap_id in the target
cap_id give_cap(cap_id cap, cap_id donation){
	syscall( 7 , cap , donation , 0 , 0, cap_id );
}

// now what if we dont want our cap anymore,
// this will shutdown a cap,
// the follow is ipc_cap specific (anything else will shutdown gracefully)
// the other end can find out when the run a ANY cap recv
// it will pick this cap, with a size of 0
// or when they try to recv from this cap, they will get 0, with error as CAP_DEAD
bool cap_destroy(cap_id cap){
	syscall( 8 , cap , 0 , 0 , 0 , bool );
}

// now, about communicating with others
// first we need to say something to them
// this needs to be a short message, we dont wanna go hammering the system (max 4 or 8kb)
bool ipc_reply(cap_id cap, void *message, size_t size){
	syscall( 9 , cap , message , size , 0, bool );
}

// now we wanna grab some messages
// set *cap = 0 to get ANY message (and it says who it was from)
size_t ipc_recv(cap_id *cap, void *message, size_t size , bool block){
	syscall( 10 , cap , message , size , block , size_t );
}

// now we have determined that async normally turns into sync anyways
// so lets combind them
// message gets overwriten with the incoming data, return 0 on error
size_t ipc_send(cap_id cap, void *message, size_t size){
	syscall( 11 , cap , message , size , 0 , size_t );
}

// create a memory mapped area of memory between 2 processes
cap_id ipmm_create( cap_id cap , size_t size ){
	syscall( 12 , cap , size , 0 , 0 , cap_id );
}

bool ipmm_details( cap_id cap , pointer *addr , size_t *size, bool *endian ){
	syscall( 13 , cap , addr , size , endian , bool );
}

bool ipmm_update( cap_id cap ){
	syscall( 14 , cap , 0 , 0 , 0 , bool );
}

bool ipmm_destroy( cap_id cap ){
	syscall( 15 , cap , 0 , 0 , 0 , bool );
}

// now, about processes
// lets create ourselfs our another thread
// start (eip) and stack (esp) need to be supplied
// returns a cap_id, so you can control the thread (sleep,wake,kill)
cap_id thread_create(pointer start, pointer stack){
	syscall( 16 , start , stack , 0 , 0 , cap_id );
}

// now to force a pause
bool thread_pause(cap_id cap){
	syscall( 17 , cap , 0 , 0 , 0 , bool );
}
// force resume
bool thread_resume(cap_id cap){
	syscall( 18 , cap , 0 , 0 , 0 , bool );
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
	syscall( 21 , cap , 0 , 0 , 0 , bool );
}

// give up for a bit
bool yield(void){
	syscall ( 22 , 0 , 0 , 0 , 0 , bool );
}

// now if we are something like elfload
// we need to create processes
// force_local is for things like devmgr (for creating drivers)
cap_id create_process(bool force_local , char *machine_type , size_t size){
	syscall( 23 , force_local , machine_type , size , 0 , cap_id );
}

// well now we need to map in memory to them
// so lets see
// map an address from our range to thiers
// start = remote address
// local = our start address
// size = len
bool process_map(cap_id cap, pointer start, pointer local, size_t size){
	syscall( 24 , cap , start , local , size , bool );
}

// now we need to be able to start the remote process
// to do that we need to be able to create threads in thier address space
// same as create_process, but runs remotely
bool process_thread_create(cap_id cap, pointer start, pointer stack){
	syscall( 25 , cap , start , stack , 0 , bool );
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
