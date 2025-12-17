

foo: src/main.c
	$(CC) --std=c23 -g -Werror -Wextra -fsanitize=address $^ -o $@
