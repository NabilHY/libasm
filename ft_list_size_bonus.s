section .text

global ft_list_size

ft_list_size:
  xor eax, eax
  cmp rdi, 0
  je .done
  mov rsi, rdi
 
.count_loop:
  cmp rsi, 0
  je .done
  mov rsi, qword [rsi + 8]
  inc eax
  jmp .count_loop
 
.done:
  ret
