; This is the helper function for create_thread

segment .text

global create_thread_helper:function
extern __run_thread ; (it's hidden: so this can call it wherever libc is)

create_thread_helper:
	; On the top of stack we have what libc knows about this thread, which is
	; __run_thread's parameter. (The stack's aligned to 16 bytes, and has to be
	; whenever something's called.)

	; Clear ebp, so backtraces will end here
	xor ebp, ebp
%ifidn __OUTPUT_FORMAT__, elf64
	mov rdi, [rsp]
%endif
	call __run_thread ; this is our only purpose in life :-)
