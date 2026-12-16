extern malloc
extern ft_strlen
extern ft_strcpy

section .text

global ft_strdup

; rdi contains string address
; rsx shall store the string length
; store lenghht of string
; the caller must align a 16 byte boundary before executing CALL

ft_strdup:
; rdi
  push rdi
  call ft_strlen
  mov rdi, rax
  inc rdi
  call malloc
  cmp rax, 0
  je .null
  ; retrieve rdi old value 
  mov rsi, [rsp]
  mov rdi, rax
  call ft_strcpy
  pop rdi
  ret

.null:
  pop rdi
  ret
