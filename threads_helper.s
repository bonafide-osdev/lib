; This is the helper function for create_thread

extern exit_thread_sys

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
	; More to the point, we have to figure out where our
	; stack is...
	call exit_thread_sys

segment .bss
resd 1023 ; 4KB of stack :-S - free() could use lots of memory
exit_stack resd 1
