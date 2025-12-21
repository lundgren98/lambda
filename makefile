
SRC_DIR = src
OBJ_DIR = build
SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))
CFLAGS = --std=c23 -g -Werror -Wextra -Wpedantic -Wformat=2 -Wnonnull -Wimplicit-fallthrough=5 -fsanitize=address
LDFLAGS = -fsanitize=address

foo: $(OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(OBJ_DIR)/%.o:  $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $? -o $@

$(OBJ_DIR):
	mkdir $(OBJDIR)
