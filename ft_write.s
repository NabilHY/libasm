; to inspect syscall definitions on sys
; grep -E '__NR_(read|write|close|exit|mmap) ' /usr/include/asm/unistd_64.h
; man syscall
; int *__errno_location(void)

;The __errno_location() function shall 
;return the address of the errno variable for the current thread.
;__errno_location() is not in the source standard; 
;it is only in the binary standard.

extern __errno_location

global ft_write

section .text

ft_write:
  mov eax, 1
  syscall
  cmp rax, 0
  ; SF ≠ OF
  jl .errno_handle
  ret

; rax has a negative value that has needs to be in positive with -1 returned ,
; value shall be assigned to errno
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
