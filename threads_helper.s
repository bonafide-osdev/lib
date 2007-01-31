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

	call set_thread_data ; for exit_thread, which has to free it
	add esp, 4

	pop eax ; procedure to call
	call eax ; its stack is OK
	call exit_thread ; this is our only purpose in life :-)
