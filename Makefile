NAME := ft_ls
TEST_NAME := run_tests

CC := gcc

#-Werror
CFLAGS := -g -Wall -Wextra  -fsanitize=address 
LD_FLAGS := -fsanitize=address
LIBFT := ./libft/libft.a

SRC = \
	src/main.c \
	src/cmp_utils.c \
	src/init_exit.c \
	src/print_info.c \
	src/utils.c

OBJ = $(SRC:src/%.c=obj/%.o)

INCLUDE := -Ilibft

.PHONY: all clean fclean re

all: $(NAME)

$(NAME): $(LIBFT) $(OBJ)
	@$(CC) $(CFLAGS) $(OBJ) $(LIBFT) -o $(NAME) $(LD_FLAGS)

$(LIBFT):
	@test -d libft || git clone https://github.com/FabianRapp/libft.git
	@cd libft && make "CFLAGS=$(CFLAGS)"

$(OBJ): src/ft_ls.h

obj/%.o: src/%.c
	@mkdir -p obj
	@$(CC) $(INCLUDE) $(CFLAGS) -c $< -o $@

obj/%.o: %.c
	@mkdir -p obj
	@$(CC) $(INCLUDE) $(CFLAGS) -c $< -o $@

clean:
	(cd libft && make clean) || true
	rm -f $(OBJ)

fclean: clean
	rm -rf obj
	rm -f $(NAME)
	(cd libft && make fclean) || true


re: fclean all
