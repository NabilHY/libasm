NAME		= libasm.a

AS			= nasm
ASFLAGS = -f elf64 -g -F dwarf
CFLAGS = -std=gnu17

SRCS		= ft_strlen.s ft_strcpy.s  \
ft_strcmp.s ft_write.s ft_read.s  \
ft_strdup.s ft_calloc.s

SRCS_BONUS = ft_list_size_bonus.s  \
						 ft_list_push_front_bonus.s \
						 ft_list_remove_if_bonus.s \
						 ft_list_sort_bonus.s \
						 ft_atoi_base_bonus.s \
						 ft_simd_memchr_bonus.s

OBJS		= $(SRCS:.s=.o)
OBJS_BONUS	= $(SRCS_BONUS:.s=.o)

TEST_BIN	= test_libasm
BONUS_TEST_BIN = btest-lib

all: $(NAME)

$(NAME): $(OBJS)
		ar rcs $(NAME) $(OBJS)

bonus: $(OBJS) $(OBJS_BONUS)
		ar rcs $(NAME) $(OBJS) $(OBJS_BONUS)

%.o: %.s
		$(AS) $(ASFLAGS) $< -o $@

test: bonus
	cc test_libasm.c  -Wall -Wextra -Werror $(NAME) -o $(TEST_BIN)
	./$(TEST_BIN)

bonus_test: bonus
	$(CC) $(CFLAGS) test_libasm.c $(NAME) -o $(BONUS_TEST_BIN)
	./$(BONUS_TEST_BIN)

clean:
		rm -f $(OBJS) $(OBJS_BONUS) $(TEST_BIN)

fclean: clean
		rm -f $(NAME)

re: fclean all

.PHONY: all bonus clean fclean re test bonus_test
