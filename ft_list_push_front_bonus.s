extern malloc

section .text

global ft_list_push_front

ft_list_push_front:
  cmp rdi, 0
  je .done
  push rdi
  push rsi
  mov rdi, 16

  sub rsp, 8
  call malloc
  add rsp, 8
  pop rsi
  pop rdi

  cmp rax, 0

  je .done
  mov rcx, [rdi]
  mov [rax], rsi
  mov [rax + 8], rcx
  mov [rdi], rax
  ret

.done:
  ret

