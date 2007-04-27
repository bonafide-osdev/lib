; This is the helper function for create_thread

segment .text

global create_thread_helper:function
extern exit_thread
extern set_thread_data

create_thread_helper:
	; On the top of stack we have where the stack starts,
	; then the procedure to call, then its parameter. (The stack's aligned to
	; 16 bytes, and has to be whenever something's called.)

	; Clear ebp, so backtraces will end here
%ifidn __OUTPUT_FORMAT__, elf64
	xor ebp, ebp
	mov rdi, [rsp]
	call set_thread_data ; for exit_thread, which has to free it
	mov rdi, [rsp + 16]
	call [rsp + 8]
%else
	xor ebp, ebp
	call set_thread_data ; for exit_thread, which has to free it
	mov eax, [esp + 4]
	mov ecx, [esp + 8]
	mov [esp], ecx
	call eax
%endif
	call exit_thread ; this is our only purpose in life :-)
