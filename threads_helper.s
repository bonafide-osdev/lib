; This is the helper function for create_thread

segment .text

global create_thread_helper:function
extern exit_thread
extern set_thread_data

create_thread_helper:
	; On the top of stack we have where the stack starts,
	; then the procedure to call
	; Past that are the parameters to the procedure;
	; we just leave them.

%ifidn __OUTPUT_FORMAT__, elf64
	; (AMD64 has the first 6 parameters in registers: there's always at
	; least that many here. The stack's aligned to 16 bytes once they're gone)
	mov rdi, [rsp]
	call set_thread_data ; for exit_thread, which has to free it
	add rsp, 8

	pop rax ; procedure to call
	pop rdi
	pop rsi
	pop rdx
	pop rcx
	pop r8
	pop r9
	xor ebp, ebp
	call rax
	call exit_thread ; this is our only purpose in life :-)
%else
	call set_thread_data ; for exit_thread, which has to free it
	add esp, 4

	pop eax ; procedure to call
	call eax ; its stack is OK
	call exit_thread ; this is our only purpose in life :-)
%endif
