global ft_simd_memchr

section .text

; rdi - const void *s
; rsi - int c
; rdx - size_t n


; rdi - ptr
; sil - c
; rdx - n
; rcx - chunks
; r8 - remaining
; r9 - offfset
; eax - mask / index
; xmm0 - data / result
; xmm1 - target
ft_simd_memchr:
  test rdi, rdi
  jz .done

  mov rcx, rdx
  shr rcx, 4
  mov r8, rdx
  and r8, 0xF
  xor r9, r9
  ; movd wont accept an 8 bit register as s oper
  movd xmm1, esi
  punpcklbw xmm1, xmm1
  punpcklwd xmm1, xmm1
  pshufd xmm1, xmm1, 0

.simd_loop:
  test rcx, rcx
  jz .scalar_loop

  movdqu xmm0, [rdi + r9]
  pcmpeqb xmm0, xmm1
  pmovmskb eax, xmm0

  test eax, eax
  jz .update_loop

  bsf eax, eax
  add rax, r9
  lea rax, [rax + rdi]
  ret

.update_loop:
  add r9, 16
  sub rcx, 1
  jmp .simd_loop

.scalar_loop:
  test r8, r8
  jz .done

  cmp sil, [rdi + r9]
  je .match_found

  add r9, 1
  sub r8, 1
  jmp .scalar_loop

.done:
  xor rax, rax
  ret

.match_found:
  lea rax, [rdi + r9]
  ret

