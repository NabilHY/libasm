extern malloc
extern __errno_location

global ft_calloc

section .text

; the count shall be perserved post malloc

ft_calloc:
  push r12

  mov rax, rdi
  mul rsi
  mov rdi, rax
  cmp rdx, 0
  jne .overflow
  mov r12, rdi
  call malloc
  cmp rax, 0
  je .malloc_null
  xor rcx, rcx
  jmp .null_loop

.overflow:
  call __errno_location
  mov dword [rax], 12
  xor rax, rax
  pop r12
  ret

.malloc_null:
  xor rax, rax
  pop r12
  ret

; rax shall hold the address
; rcx shall be the counter
; r12 holds the count of bytes
.null_loop:
  cmp rcx, r12
  je .done
  mov byte[rax + rcx], 0
  inc rcx
  jmp .null_loop
  ret

.done:
  pop r12
  ret
