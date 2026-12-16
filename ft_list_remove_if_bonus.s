; god help us

%macro save_regs 0
    push rdi
    push rsi
    push rdx
    push rcx
    push r8
    push r9
    push r10
    push r11
%endmacro

%macro restore_regs 0
    pop r11
    pop r10
    pop r9
    pop r8
    pop rcx
    pop rdx
    pop rsi
    pop rdi
%endmacro

global ft_list_remove_if
extern free

section .text

; rdi - **bl
; rsi - data-ref
; rdx - cmp func ptr
; rcx - node cleanup func

; r8, r9, r10, r11 --- caller saved
; r8 node
; r9 prev

ft_list_remove_if:
  cmp rdi, 0
  je .return

  mov r8, [rdi]
  cmp r8, 0
  je .return

  xor r9, r9 ; prev-
  mov r11, [r8 + 8] ; next
  jmp .list_travers
  ret
; r10 - current data
; r11 - next
; r8 node

.list_travers:
  test r8, r8
  jz .return

  mov r10, [r8]
  mov r11, [r8 + 8]
  save_regs
  sub rsp, 8
  call .call_cmp
  add rsp, 8
  restore_regs
  cmp rax, 0
  je .match_data
  mov r9, r8
  mov r8, [r8 + 8]
  cmp r8, 0
  je .return
  jmp .list_travers

.frst_node:
  mov [rdi], r11
  jmp .cleanup

.traverse:
  mov [r9 + 8], r11
  jmp .cleanup

.cleanup:
  save_regs
  sub rsp, 8
  call .call_free
  add rsp, 8
  restore_regs

  save_regs
  sub rsp, 8
  mov rdi, r8
  call free
  add rsp, 8
  restore_regs

  mov r8, r11
  jmp .list_travers

.match_data:
  cmp r9, 0
  je .frst_node
  jne .traverse

.call_free:
  mov rdi, r10
  call rcx
  ret

.call_cmp:
  mov rdi, r10
  call rdx
  ret

.return:
  ret
