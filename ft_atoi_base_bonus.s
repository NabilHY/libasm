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

%macro check_whitespace 2
    cmp %1, ' '
    je %2
    cmp %1, 9
    jb %%done
    cmp %1, 13
    jbe %2
%%done:
%endmacro

extern ft_strlen
global ft_atoi_base

section .text

ft_atoi_base:
    save_regs
    mov rdi, rsi
    call ft_strlen
    restore_regs

    cmp rax, 2
    jb .return_zero

    mov rdx, rax            ; lbase
    xor rcx, rcx            ; i = 0

.base_check:
    cmp rcx, rdx
    jae .base_checked

    save_regs
    lea rdi, [rsi + rcx + 1]        ; base + i + 1
    movzx esi, byte [rsi + rcx]     ; base[i]
    call exist
    restore_regs

    test eax, eax
    jnz .return_zero
    inc rcx
    jmp .base_check

.base_checked:
    mov r10d, 1                     ; sign

.check_space:
    mov al, [rdi]
    check_whitespace al, .skip_space
    jmp .check_sign
.skip_space:
    inc rdi
    jmp .check_space

.check_sign:
    mov al, [rdi]
    cmp al, '-'
    je .negative
    cmp al, '+'
    je .skip_sign
    xor r11, r11                    ; result = 0
    jmp .digits
.negative:
    neg r10d
.skip_sign:
    inc rdi
    jmp .check_sign

.digits:
    movzx r8d, byte [rdi]
    test r8b, r8b
    jz .done

    save_regs
    movzx edi, r8b                  ; arg: char c (rsi = base already)
    call ibase
    restore_regs

    test rax, rax
    js .done                        ; not in base -> stop
    imul r11, rdx
    add r11, rax
    inc rdi
    jmp .digits

.done:
    mov rax, r11
    imul eax, r10d                  ; result * sign
    ret

.return_zero:
    xor eax, eax
    ret

; ---------- helpers ----------

; dil = c, rsi = base -> rax = index or -1
ibase:
    xor edx, edx
.loop:
    mov cl, [rsi + rdx]
    test cl, cl
    jz .not_found
    cmp cl, dil
    je .found
    inc rdx
    jmp .loop
.found:
    mov eax, edx
    ret
.not_found:
    mov rax, -1
    ret

; rdi = str, sil = c -> eax = 1 if invalid char or found in str, else 0
exist:
    cmp sil, ' '
    je .invalid
    cmp sil, 9
    je .invalid
    cmp sil, 10
    je .invalid
    cmp sil, 11
    je .invalid
    cmp sil, 12
    je .invalid
    cmp sil, 13
    je .invalid
    cmp sil, '+'
    je .invalid
    cmp sil, '-'
    je .invalid

    xor edx, edx
.dup:
    mov cl, [rdi + rdx]
    test cl, cl
    jz .valid
    cmp sil, cl
    je .invalid
    inc rdx
    jmp .dup

.valid:
    xor eax, eax
    ret
.invalid:
    mov eax, 1
    ret
