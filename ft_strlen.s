; assembled through " nasm -f elf64 ft_strlen.s -o ft_strlen.o "

global ft_strlen

section .text

ft_strlen:
	xor rax, rax
	cmp byte [rdi], 0 ; if (str == 0) : return 
	je done

char_count:
	inc rax
	cmp byte [rdi + rax], 0
	jne char_count

done:
	ret
 