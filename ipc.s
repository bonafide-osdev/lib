; Implementations of send_ipc and receive_ipc_basic, instead of doing it in C
; and hoping GCC doesn't clobber the wrong registers.
; Probably not very efficient, but...
;
; Both take their arguments on the stack (cdecl) and keep the registers C
; expects kept. Data or shared memory of size 0 is passed as a null pointer.

segment .text

; Loads the system call's registers from the arguments, which start at
; [esp+20] once the four registers are pushed (above them is the return
; address)
%macro load_args 0
	mov ebp, [esp+44]	; shared size
	mov ebx, [esp+40]	; shared memory
	mov edi, [esp+36]	; size
	mov esi, [esp+32]	; data
	mov edx, [esp+28]	; code
	mov ecx, [esp+24]	; tid
	mov eax, [esp+20]	; pid
	test edi, edi
	jnz %%data
	xor esi, esi
%%data:
	test ebp, ebp
	jnz %%shared
	xor ebx, ebx
%%shared:
%endmacro

; void send_ipc(thread_num to, u32 code, void *data, size_t size,
;	void *shared_data, size_t shared_size)
global send_ipc:function
send_ipc:
	push ebp
	push ebx
	push esi
	push edi
	load_args
	int 0x31
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret

; void receive_ipc_basic(pid_t *pid, tid_t *tid, u32 *code, void *data,
;	size_t size, void *shared_data, size_t shared_size)
; *pid, *tid and *code say what to wait for, and get who sent it and its code
global receive_ipc_basic:function
receive_ipc_basic:
	push ebp
	push ebx
	push esi
	push edi
	load_args

	; Dereference pointers
	mov eax, [eax]
	mov ecx, [ecx]
	mov edx, [edx]
	int 0x32

	; Read results back into variables
	mov esi, [esp+20]
	mov [esi], eax
	mov esi, [esp+24]
	mov [esi], ecx
	mov esi, [esp+28]
	mov [esi], edx

	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
