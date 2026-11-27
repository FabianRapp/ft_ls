NAME := ft_ls
TEST_NAME := run_tests

CC := gcc
#-fsanitize=address 
CFLAGS := -g -fsanitize=address 
LD_FLAGS := -fsanitize=address
LIBFT := ./libft/libft.a

SRC = src/main.c

TEST_SRC = test.c
TEST_OBJ = $(TEST_SRC:%.c=%.o)

INCLUDE := -Ilibft

.PHONY: clean fclean re tests test

all: $(NAME) tests

$(NAME): $(SRC) $(LIBFT)
	@$(CC) $(CFLAGS) $(SRC) $(INCLUDE) $(LIBFT) -o $(NAME) $(LD_FLAGS)


$(LIBFT):
	git clone https://github.com/FabianRapp/libft.git
	@cd libft && make "CFLAGS=$(CFLAGS)"

%.o: %.c
	@$(CC) $(INCLUDE) $(CFLAGS) -c $< -o $@

clean:
	cd libft && make clean
	rm -f $(TEST_OBJ)
	rm -f $(NAME)

fclean: clean
	rm -rf obj
	rm -f $(TEST_NAME)
	cd libft && make fclean


tests: $(TEST_OBJ) $(LIBFT)
	@$(CC) $(CFLAGS) $(INCLUDE) $(TEST_OBJ) $(LDFLAGS) $(OBJS) $(LIBFT) -o $(TEST_NAME)


test: tests
	@./$(TEST_NAME)

re: fclean $(NAME)
