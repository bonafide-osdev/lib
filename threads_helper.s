; This is the helper function for create_thread (and also exit_thread)

extern stacks_lock
extern thread_stacks
extern grab_lock
extern release_lock
extern free

segment .text

global create_thread_helper
global exit_thread

create_thread_helper:
	; On the top of stack we have the procedure to call
	; Past that are the parameters to the procedure;
	; we just leave them. All we need to do is pop our
	; parameter so the procedure doesn't get it.
	
	pop eax ; procedure to call
	call eax ; its stack is OK
	call exit_thread ; this is our only purpose in life :-)

exit_thread:
	; Well, this one is hilariously funny :-P
	; We have to free the stack which we're given
	; So we need to move onto another stack
	; The other stack has to have a lock, so
	; only one thread can exit at a time
	
	; First of all, grab the stack lock
	push stacks_lock
	call grab_lock
	add esp, 4

	; Get our TID into ecx
	int 0x3B
	shr ecx, 12
	
	; Get our stack and reset it
	mov eax, 0
	xchg [thread_stacks + ecx * 4], eax

	; Move onto the temporary stack
	mov esp, exit_stack

	; Free our existing stack
	push ecx

	push eax
	call free
	add esp, 4

	pop ecx

	; Release the lock. Now we won't have any stack at all!
	; So we must release the lock directly
	mov dword [stacks_lock], 0

	; Now we can exit the thread
	int 0x3A

segment .bss
resd 1023 ; 4KB of stack :-S - free() could use lots of memory
exit_stack resd 1
