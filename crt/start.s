; The startup code for every program, C or C++ (svn r572 merged libc++'s
; startcpp.s into it): sets up the stack, then cstart.c does the rest (svn
; r688)
extern __BFOS_start
extern edata
extern end
extern tos_addr

global tos
global start:function
global _start:function

; (the header the kernel and elfload read is in startbin.s, for programs the
; kernel starts; elfload reads the ELF header)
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

	mov eax, 0x1000000
	int 0x40

	test rax, rax		; no memory
	jz .small_stack
	lea rsp, [rax + 0x1000000]
	jmp .have_stack
.small_stack:
	mov rsp, tos
.have_stack:
	and rsp, -16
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

	; A 16MB stack (balloc), from its top: the stack grows down
	mov eax, 0x1000000
	int 0x40

	cmp eax, 0		; no memory
	je .small_stack
	lea esp, [eax + 0x1000000]
	jmp .have_stack
.small_stack:
	mov esp, tos
.have_stack:
	and esp, 0xfffffff0
	mov [tos_addr], esp

	xor ebp, ebp		; the end of backtraces
	call __BFOS_start	; starts libc and the program; never returns
%endif

; 4KB stack, used if the big one can't be allocated
segment .bss
alignb 16
resb 4080
tos resb 16
