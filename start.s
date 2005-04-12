extern entry
extern __stdio_startup
extern __stdio_shutdown
extern __fenv_startup
extern exit_thread_sys
extern end_of_data
extern end_of_bss

global tos

segment .magic

dd 'BFOS'
dd 'APPL'
dd 0 - 'BFOS' - 'APPL'
dd end_of_data
dd end_of_bss
dd start_point

segment .text

start_point:
	; Reset the BSS
	mov edi, end_of_data
	mov ecx, end_of_bss
	sub ecx, edi

	mov eax, 0
	shr ecx, 2
	cld
	rep stosd

	; A 1MB stack (virt_alloc), from its top: the stack grows down
	; (svn started at the bottom until svn r551)
	mov eax, 0x100000
	int 0x38

	cmp eax, -1		; kern_null: no memory
	je .small_stack
	lea esp, [eax + 0x100000]
	jmp .have_stack
.small_stack:
	mov esp, tos
.have_stack:
	and esp, 0xfffffff0
	
	call __stdio_startup	; startup the libc
	call __fenv_startup

	call entry

	call __stdio_shutdown	; shutdown the libc

	call exit_thread_sys

; 4KB stack, used if the big one can't be allocated
segment .bss
resd 1023
tos resd 1
