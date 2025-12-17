

foo: src/main.c
	$(CC) --std=c23 -g -Werror -Wextra -Wpedantic -Wimplicit-fallthrough=5 -fsanitize=address $^ -o $@
