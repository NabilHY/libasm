# Libasm

`libasm.a` is a C-callable static library written in x86-64 assembly. It implements the seven mandatory routines and six bonus routines in the Libasm v6.0 subject. The project explores what a C prototype leaves implicit: where arguments arrive, how wide a value is, who owns a register across a call, and how a kernel error becomes visible to the caller.

## Build and test

**Target:** x86-64 Linux with glibc. The Makefile uses NASM (Intel syntax, ELF64 with DWARF debug information), Make and `ar`. A C compiler links the test programs against the archive; `libasm.h` declares the interface. The syscall numbers and `__errno_location` used here are specific to this target.

```sh
make
cc -std=gnu17 -fPIE -pie main.c libasm.a -o /tmp/libasm-smoke
/tmp/libasm-smoke                         # Mandatory smoke tests passed

make bonus
cc -std=gnu17 -fPIE -pie simd.c libasm.a -o /tmp/libasm-simd
/tmp/libasm-simd abcdefghijklmnopXYZ 88 16   # (null)
/tmp/libasm-simd abcdefghijklmnopXYZ 88 17   # XYZ

make fclean
```

`main.c` checks string behavior, a pipe round trip, end-of-file and invalid file descriptors; it does **not** exercise `ft_calloc`. After `make bonus`, `main_ll.c` is a separate list demo and `atoi_base.c` a conversion driver. A separate test harness, not distributed here, passed 201/201 checks in a position-independent executable (PIE). The local smoke test and the external suite are not equivalent.

## From C to assembly: the System V AMD64 ABI

The application binary interface (ABI) is the contract between a compiled C caller and an assembly function. For the integer and pointer arguments used here, the first six arrive in `rdi`, `rsi`, `rdx`, `rcx`, `r8`, `r9`. Pointers and 64-bit integer results return in `rax`; an `int` result is read from `eax`.

**Who keeps a value alive?** A callee may overwrite `rax`, `rcx`, `rdx`, `rsi`, `rdi` and `r8`–`r11`. If it uses `rbx`, `rbp` or `r12`–`r15`, it must restore them before returning. It must also unwind its own stack use. For these calls, `rsp` is a multiple of 16 immediately **before** `call`. The eight-byte return address means that on entry to the callee, `rsp % 16 == 8`.

[`ft_strdup`](ft_strdup.s) needs the source pointer twice: to measure the string, then to copy it. `push rdi` saves the pointer, not the string, and aligns the stack for the nested calls. That frees `rdi` to carry `length + 1` to `malloc`. On success, `mov rsi, [rsp]` recovers the source without popping it; `ft_strcpy` returns the allocated destination. Both return paths balance the push. `call malloc wrt ..plt` requests a call through the Procedure Linkage Table, letting a PIE call shared libc. That modifier affects linking, not stack alignment.

A less obvious ABI test is [`ft_list_remove_if`](ft_list_remove_if_bonus.s). It calls a C comparator through a function pointer and tests `eax`, not `rax`: the callback promised an `int`, not a 64-bit result. It saves the next node before unlinking and freeing the current one. Tests with one familiar comparator can miss a wrong return width or a misaligned nested call; a separate callback probe checked both.

## Bytes, allocation and kernel errors

- **Address versus value:** In [`ft_strlen`](ft_strlen.s), `rdi` is the string address; `cmp byte [rdi + rax], 0` reads one byte at an offset. The first zero byte ends the loop, so the offset is the length. `ft_strcpy` uses the same addressing, but must also write the terminator and return the original destination. `ft_strcmp` adds a width decision: `movzx` makes `0xff` equal to 255 rather than −1 before subtraction. This preserves unsigned-byte ordering.
- **Allocation before initialization:** [`ft_calloc`](ft_calloc.s) uses unsigned `mul rsi` to compute `nmemb * size` in `rdx:rax`. Nonzero `rdx` means the product cannot fit in `size_t`; passing just the low half to `malloc` would request the wrong size. Instead it returns `NULL` with `errno = ENOMEM`. On success it zeros exactly the checked byte count, kept in `r12` across `malloc`.
- **A syscall is not a C call:** [`ft_read`](ft_read.s) and [`ft_write`](ft_write.s) put Linux syscall number 0 or 1 in `rax`. The first three arguments already match: file descriptor, buffer and count. Linux x86-64 uses `r10`, not `rcx`, for a fourth syscall argument; `syscall` clobbers `rcx` and `r11`. Both wrappers return a successful byte count unchanged. On failure they preserve the positive error number in `r12d`, call `__errno_location`, store the number through the returned pointer and return `-1`. Thus `-EBADF` from the kernel becomes two distinct C results: `-1` in `rax` and `EBADF` in the calling thread’s `errno`.

## Bonus: parsing and lists

[`ft_atoi_base`](ft_atoi_base_bonus.s) separates validation from conversion. It rejects alphabets shorter than two bytes, duplicates, signs and whitespace. It then advances the input pointer past whitespace and signs, flipping the sign for each `-`. Each recognized symbol contributes its alphabet index: `result = result * base_length + index`. With alphabet `01`, `"  --101x"` yields 5; `x` ends conversion without discarding the prefix. Save/restore macros protect the input pointer, alphabet and accumulator across helper calls while leaving the return register available for the digit index.

The list routines use the `t_list` layout in [`libasm.h`](libasm.h): `data` at offset 0, `next` at offset 8. `ft_list_push_front` changes the caller’s head through a pointer to that pointer. `ft_list_size` only follows links. `ft_list_sort` swaps adjacent **payload pointers**, not nodes; `ft_list_remove_if` changes links and releases both payload and node using their respective cleanup functions.

## SIMD: finding the first matching byte

[`ft_simd_memchr`](ft_simd_memchr_bonus.s) searches a byte count, not a C string: zero is searchable data. It uses SSE2 single-instruction, multiple-data operations on 128-bit XMM registers. The target’s low byte is repeated across 16 lanes. Three instructions turn one chunk into a match mask:

```nasm
movdqu   xmm0, [rdi + r9]  ; load 16 bytes; the input need not be aligned
pcmpeqb  xmm0, xmm1        ; each matching lane becomes 0xff, others 0x00
pmovmskb eax, xmm0         ; one high bit per lane; bit 0 represents byte 0
```

A nonzero mask means at least one match. `bsf` finds the lowest set bit, so two matches in one chunk still produce the first address. An unaligned load is **not** permission to read past the buffer: the loop loads only `n / 16` complete chunks, then checks the remaining `n % 16` bytes individually. The two commands above test this boundary: `X` (byte value 88) is excluded at length 16 and found at length 17. The driver prints the suffix starting at the match; the assembly function returns a pointer.

## Technical references

- [System V AMD64 ABI](https://gitlab.com/x86-psABIs/x86-64-ABI): register ownership, return widths and stack alignment.
- [Linux `syscall(2)`](https://man7.org/linux/man-pages/man2/syscall.2.html): register conventions at the kernel boundary.
- [NASM: ELF output and relocations](https://www.nasm.us/doc/nasm09.html): `wrt ..plt` and external calls.

## AI usage disclosure

I used AI as an interactive mentor while writing the assembly: to clarify instructions, memory addressing, register lifetimes and ABI rules through examples and guided questions. I also used it to explore SSE2 intrinsics in small C experiments before implementing the assembly search, discuss debugging hypotheses and test cases, and organize my technical notes. During review, AI identified PIE-linking and callback issues, proposed concrete code changes, supplied smoke-test code and helped draft this README. Those contributions go beyond explanation; passing their tests is not a substitute for understanding the changes. I remain responsible for understanding the code, testing its behavior and defending the implementation I submit.
