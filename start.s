; The startup code for every program, C or C++ (svn r572 merged libc++'s
; startcpp.s into it)
extern entry
extern __stdio_startup
extern __stdio_shutdown
extern __fenv_startup
extern exit_thread_sys
extern _main
extern _atexit
extern edata
extern end
extern tos_addr

global tos

; The header the kernel and elfload read
segment .magic

dd 'BFOS'
dd 'APPL'
dd 0 - 'BFOS' - 'APPL'
dd edata
dd end
dd start_point

segment .text

start_point:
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

	; A 16MB stack (virt_alloc), from its top: the stack grows down
	mov eax, 0x1000000
	int 0x38

	cmp eax, -1		; kern_null: no memory
	je .small_stack
	lea esp, [eax + 0x1000000]
	jmp .have_stack
.small_stack:
	mov esp, tos
.have_stack:
	and esp, 0xfffffff0
	mov [tos_addr], esp

	call __stdio_startup	; startup the libc
	call __fenv_startup
	call _main		; C++ constructors

	call entry

	call _atexit		; C++ destructors
	call __stdio_shutdown	; shutdown the libc

	call exit_thread_sys

; 4KB stack, used if the big one can't be allocated
segment .bss
resd 1023
tos resd 1
