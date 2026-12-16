extern __errno_location

global ft_read

section .text

ft_read:
  mov rax, 0
  syscall
  cmp rax, 0
  jl .errno_handle
  ret

.errno_handle:
  push r12
  mov r12d, eax
  neg r12d
  call  __errno_location
  mov dword [rax], r12d
  pop r12
  mov rax, 1
  neg rax
  ret
