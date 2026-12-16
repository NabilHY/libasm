%macro save_regs 0
    push rdi
    push rsi
    push rdx
    push rcx
    push r8
    push r9
    push r10
    push r11
    sub rsp, 8
%endmacro

%macro restore_regs 0
    add rsp, 8
    pop r11
    pop r10
    pop r9
    pop r8
    pop rcx
    pop rdx
    pop rsi
    pop rdi
%endmacro

global ft_list_sort

section .text

; rdi begin_list 
; rsi strcmp
; r8 swapped
; r9 res
; r10 current
; r11 next

; rdx - rcx - r8 - r9 - r10

ft_list_sort:
  cmp rdi, 0
  je .return
  cmp qword [rdi], 0
  je .return
  mov r8, 1

.outer:
  mov r8, 0
  mov r10, [rdi]

.inner:
  cmp qword [r10 + 8], 0
  je .end_pass
  mov r11, [r10 + 8]
  save_regs
  mov rdx, rsi
  mov rdi, [r10]
  mov rsi, [r11]
  call rdx
  restore_regs
  cmp eax, 0
  jg .swap

.next_node:
  mov r10, r11
  jmp .inner

.swap:
  save_regs
  mov rdx, [r10]
  mov rcx, [r11]
  mov [r10], rcx
  mov [r11], rdx
  restore_regs
  mov r8, 1
  jmp .next_node


.end_pass:
  cmp r8, 1
  je .outer
  ret

.return:
  ret
