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

	mov esp, tos
	and esp, 0xfffffff0
	
	call __stdio_startup	; startup the libc
	call __fenv_startup

	call entry

	call __stdio_shutdown	; shutdown the libc

	call exit_thread_sys

; 4KB stack, at the moment
segment .bss
resd 1023
tos resd 1
