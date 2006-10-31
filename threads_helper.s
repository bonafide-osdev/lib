; This is the helper function for create_thread (and also exit_thread)

extern free

segment .text

global create_thread_helper:function
global exit_thread_helper:function
extern exit_thread

create_thread_helper:
	; On the top of stack we have the procedure to call
	; Past that are the parameters to the procedure;
	; we just leave them. All we need to do is pop our
	; parameter so the procedure doesn't get it.
	
	pop eax ; procedure to call
	call eax ; its stack is OK
	call exit_thread ; this is our only purpose in life :-)

exit_thread_helper:
	; Well, this one is hilariously funny :-P
	; We have to free the stack which we're given
	; So we need to move onto another stack
	; The other stack has to have a lock (exit_thread holds it), so
	; only one thread can exit at a time

	; Move the parameters into registers - stacks_lock is ebx, our stack
	; is eax
	mov ebx, [esp+4]
	mov eax, [esp+8]

	; Move onto the temporary stack
	mov esp, [esp+12]

	; Free our existing stack
	push eax
	call free
	add esp, 4

	; Release the lock. Now we won't have any stack at all!
	; So we must release the lock directly
	mov dword [ebx], 0

	; Now we can exit the thread
.exit:
	int 0x54 ; thread_destroy_self
	jmp .exit
