[bits 32]
[global setjmp:function]
[global longjmp:function]

; jmp_buf layout (ints): ebx, ecx, edx, esi, edi, ebp, eip, esp

[section .text]
setjmp:
	push ebp
	mov ebp, esp
; stack frame:
; ebp+8 : jmp_buf env
; ebp+4 : old eip
; ebp+0 : old ebp
; dont have to preserve eax, it is return value
	mov eax, [ebp+8]
	mov [eax +  0], ebx
	mov [eax +  4], ecx
	mov [eax +  8], edx
	mov [eax + 12], esi
	mov [eax + 16], edi
; ebp
	mov ecx, [ebp]
	mov [eax + 20], ecx
; eip
	mov ecx, [ebp+4]
	mov [eax + 24], ecx
; esp (as it will be once setjmp has returned)
	lea ecx, [ebp + 8]
	mov [eax + 28], ecx
	mov ecx, [eax + 4]

; return 0
	mov eax, 0
	pop ebp
	ret

longjmp:
; stack:
; esp+8 : int val
; esp+4 : jmp_buf env
	mov edx, [esp+4]
	mov eax, [esp+8]
; may not return 0
	test eax, eax
	jnz .notzero
	mov eax, 1
.notzero:
; ebx, ecx, esi, edi, ebp, esp; edx last, as it holds env
	mov ebx, [edx]
	mov ecx, [edx+4]
	mov esi, [edx+12]
	mov edi, [edx+16]
	mov ebp, [edx+20]
	mov esp, [edx+28]
; back to where setjmp returned, through the stack setjmp's caller had
	push dword [edx+24]
	mov edx, [edx+8]
	ret
