global ft_strcpy

section .text

ft_strcpy:
  xor rax, rax

.loop:
  mov dl, byte[rsi + rax]
  cmp dl, 0
  je .done
  mov byte [rdi + rax], dl
  inc rax
  jmp .loop

.done:
  mov byte [rdi + rax], 0
  mov rax, rdi
  ret
