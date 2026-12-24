; The startup code for every program, C or C++ (svn r572 merged libc++'s
; startcpp.s into it): sets up the stack, then cstart.c does the rest (svn
; r688)
extern __BFOS_start
extern edata
extern end
extern tos_addr

global start:function
global _start:function

; (the header the kernel and elfload read is in startbin.s, for programs the
; kernel starts; elfload reads the ELF header)
%define STACK_SIZE 0x100000
%define STACK_FIRST 0x8000

segment .text

%ifidn __OUTPUT_FORMAT__, elf64 ; AMD64
_start:
start:
	; (as for x86, below)
	mov rdi, edata
	mov ecx, edi
	neg ecx
	and ecx, 0xfff
	xor eax, eax
	cld
	rep stosb

	mov eax, STACK_SIZE
	mov esi, STACK_SIZE - STACK_FIRST
	int 0x40

	test rax, rax
	jnz .have_stack
	int 0x54
.have_stack:
	mov rdi, rsp		; what loader gave us
	lea rsp, [rax + STACK_SIZE]
	mov [rel tos_addr], rsp

	xor ebp, ebp		; the end of backtraces
	call __BFOS_start	; starts libc and the program; never returns
%else
_start:
start:
	; Reset enough of the BSS: the part in the same page as the data. The
	; kernel clears the pages after it as they're first touched.
	mov edi, edata

	mov ecx, edi
	and ecx, 0xfff
	; Now ecx contains the amount of data in the last page

	neg ecx
	add ecx, 0x1000
	; Now it contains the amount of BSS, or 4096 if it should be 0

	and ecx, 0xfff
	; Now it contains the amount at the end

	mov al, 0
	cld
	rep stosb

	; Get a stack (balloc), from its top: the stack grows down. (The kernel only
	; promises us the first part of it, and looks for the rest when it's used)
	mov eax, STACK_SIZE
	mov esi, STACK_SIZE - STACK_FIRST
	int 0x40

	test eax, eax
	jnz .have_stack
	int 0x54		; there's no memory: thread_destroy_self
.have_stack:
	mov edx, esp		; what loader gave us
	lea esp, [eax + STACK_SIZE]
	mov [tos_addr], esp

	xor ebp, ebp		; the end of backtraces
	sub esp, 12		; (so that the stack is still a multiple of 16)
	push edx
	call __BFOS_start	; starts libc and the program; never returns
%endif
