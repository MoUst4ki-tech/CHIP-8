CC          = gcc

CFLAGS      = -Wall -Wextra -Werror -Iinclude
LDFLAGS     = -lSDL2
TEST_FLAGS  = -lcriterion

SRC         = src/main/main.c \
              src/chip8/chip8.c

CORE_SRC    = src/chip8/chip8.c

TEST_SRC    = tests/test_init_and_rom.c \
              tests/test_opcodes.c \
              tests/test_cli.c

OBJ         = $(SRC:.c=.o)

TARGET      = chip8
TEST_TARGET = unit_tests

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

tests_run: $(TARGET)
	$(CC) $(CFLAGS) $(CORE_SRC) $(TEST_SRC) -o $(TEST_TARGET) $(TEST_FLAGS)
	./$(TEST_TARGET) --verbose

tests: tests_run

clean:
	rm -f $(OBJ)

fclean:
	rm -f $(OBJ) $(TARGET) $(TEST_TARGET)

re: fclean all

.PHONY: all clean fclean re tests_run tests
