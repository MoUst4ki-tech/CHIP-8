CC          = gcc

CFLAGS      = -Wall -Wextra -Werror -Iinclude
LDFLAGS     = -lSDL2
TEST_FLAGS  = -lcriterion --coverage -Wl,--wrap=fread

CORE_SRC    = src/chip8/chip8_init.c \
              src/chip8/chip8_load_rom.c \
              src/chip8/chip8_cycle.c \
              src/main/decompiler/format_opcode.c \
              src/main/decompiler/decompiler.c \
              src/gui/gui_roms.c \
              src/gui/gui_state.c

GUI_SDL_SRC = src/gui/gui_font.c \
              src/gui/gui_render.c \
              src/gui/gui_events.c \
              src/gui/gui_run.c

SRC         = src/main/main.c \
              src/main/audio_callback.c \
              src/main/map_key.c \
              $(GUI_SDL_SRC) \
              $(CORE_SRC)

TEST_SRC        = tests/test_init_and_rom.c \
                  tests/test_opcodes.c \
                  tests/test_decompiler.c \
                  tests/test_gui.c \
                  tests/test_cli.c \
                  tests/test_roms.c

ROM_TEST_SRC    = tests/test_roms.c

OBJ_DIR         = .o
OBJ             = $(patsubst %.c,$(OBJ_DIR)/%.o,$(SRC))

TARGET          = chip8
TEST_TARGET     = unit_tests
ROM_TEST_TARGET = rom_tests

all: $(TARGET)

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

tests_run: $(TARGET)
	rm -f *.gcda *.gcno
	$(CC) $(CFLAGS) $(CORE_SRC) $(TEST_SRC) -o $(TEST_TARGET) $(TEST_FLAGS)
	./$(TEST_TARGET) --verbose
	gcovr --exclude tests/
	gcovr --exclude tests/ --branches

tests: tests_run

test: tests_run

test_roms:
	$(CC) $(CFLAGS) $(CORE_SRC) $(ROM_TEST_SRC) -o $(ROM_TEST_TARGET) -lcriterion
	./$(ROM_TEST_TARGET) --verbose

all_tests : test test_roms

clean:
	rm -rf $(OBJ_DIR) *.gcda *.gcno *.gcov

fclean:
	rm -rf $(OBJ_DIR) *.gcda *.gcno *.gcov $(TARGET) $(TEST_TARGET) $(ROM_TEST_TARGET)

re: fclean all

.PHONY: all clean fclean re tests_run tests test test_roms
