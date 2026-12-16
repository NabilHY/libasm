global ft_strcmp

section .text

ft_strcmp:
  xor rax, rax

.byte_loop:
  mov r8b, byte[rdi + rax]
  mov r9b, byte[rsi + rax]
  cmp r8b, 0
  je .subtract
  cmp r9b, 0
  je .subtract
  cmp r8b, r9b
  jne .subtract
  inc rax
  jmp .byte_loop

.subtract:
  xor rax, rax
  movzx r8d, r8b
  movzx r9d, r9b
  mov eax, r8d
  sub eax, r9d
  ret
