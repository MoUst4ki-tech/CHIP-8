#include <criterion/criterion.h>
#include <stdio.h>
#include <unistd.h>
#include "chip8.h"

extern size_t __real_fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
static bool fail_next_fread = false;

size_t __wrap_fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    if (fail_next_fread) {
        fail_next_fread = false;
        return 0;
    }
    return __real_fread(ptr, size, nmemb, stream);
}

Test(chip8_init, initializes_state_and_fontset)
{
    Chip8 chip8;

    memset(&chip8, 0xAA, sizeof(Chip8));
    chip8_init(&chip8);

    cr_assert_eq(chip8.pc, CHIP8_ROM_START_ADDR);
    cr_assert_eq(chip8.I, 0);
    cr_assert_eq(chip8.sp, 0);
    cr_assert_eq(chip8.delay_timer, 0);
    cr_assert_eq(chip8.sound_timer, 0);
    cr_assert_eq(chip8.waiting_key, -1);
    cr_assert_eq(chip8.draw_flag, false);

    for (int i = 0; i < CHIP8_REG_COUNT; i++)
        cr_assert_eq(chip8.V[i], 0);
    for (int i = 0; i < CHIP8_STACK_SIZE; i++)
        cr_assert_eq(chip8.stack[i], 0);
    for (int i = 0; i < CHIP8_KEY_COUNT; i++)
        cr_assert_eq(chip8.keypad[i], 0);
    for (int i = 0; i < CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT; i++)
        cr_assert_eq(chip8.display[i], 0);

    // Fontset digit '0' (0xF0, 0x90, 0x90, 0x90, 0xF0)
    cr_assert_eq(chip8.memory[CHIP8_FONTSET_ADDR + 0], 0xF0);
    cr_assert_eq(chip8.memory[CHIP8_FONTSET_ADDR + 1], 0x90);
    cr_assert_eq(chip8.memory[CHIP8_FONTSET_ADDR + 4], 0xF0);
    // Fontset digit 'F' (0xF0, 0x80, 0xF0, 0x80, 0x80)
    cr_assert_eq(chip8.memory[CHIP8_FONTSET_ADDR + 75], 0xF0);
    cr_assert_eq(chip8.memory[CHIP8_FONTSET_ADDR + 79], 0x80);
}

Test(chip8_init, null_pointer_does_not_crash)
{
    chip8_init(NULL);
    cr_assert(true);
}

Test(chip8_load_rom, valid_rom_loads_at_0x200)
{
    Chip8 chip8;

    chip8_init(&chip8);
    cr_assert(chip8_load_rom(&chip8, "roms/test/1-chip8-logo.ch8"));
    cr_assert_neq(chip8.memory[CHIP8_ROM_START_ADDR] |
                  chip8.memory[CHIP8_ROM_START_ADDR + 1], 0);
}

Test(chip8_load_rom, nonexistent_file_returns_false)
{
    Chip8 chip8;

    chip8_init(&chip8);
    cr_assert_not(chip8_load_rom(&chip8, "roms/does_not_exist.ch8"));
}

Test(chip8_load_rom, directory_path_returns_false)
{
    Chip8 chip8;

    chip8_init(&chip8);
    cr_assert_not(chip8_load_rom(&chip8, "roms"));
}

Test(chip8_load_rom, null_filename_returns_false)
{
    Chip8 chip8;

    chip8_init(&chip8);
    cr_assert_not(chip8_load_rom(&chip8, NULL));
}

Test(chip8_load_rom, null_chip8_returns_false)
{
    cr_assert_not(chip8_load_rom(NULL, "roms/test/1-chip8-logo.ch8"));
}

Test(chip8_load_rom, empty_file_rejected)
{
    Chip8 chip8;
    const char *path = "/tmp/chip8_test_empty.ch8";
    FILE *f = fopen(path, "wb");

    cr_assert_not_null(f);
    fclose(f);

    chip8_init(&chip8);
    bool loaded = chip8_load_rom(&chip8, path);
    unlink(path);
    cr_assert_not(loaded, "An empty 0-byte ROM should be rejected");
}

Test(chip8_load_rom, max_size_rom_succeeds)
{
    Chip8 chip8;
    const char *path = "/tmp/chip8_test_max.ch8";
    const size_t max_size = CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR;
    uint8_t buf[CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR];
    FILE *f = fopen(path, "wb");

    cr_assert_not_null(f);
    memset(buf, 0x42, max_size);
    cr_assert_eq(fwrite(buf, 1, max_size, f), max_size);
    fclose(f);

    chip8_init(&chip8);
    bool loaded = chip8_load_rom(&chip8, path);
    unlink(path);

    cr_assert(loaded);
    cr_assert_eq(chip8.memory[CHIP8_ROM_START_ADDR], 0x42);
    cr_assert_eq(chip8.memory[CHIP8_MEMORY_SIZE - 1], 0x42);
}

Test(chip8_load_rom, oversized_rom_returns_false)
{
    Chip8 chip8;
    const char *path = "/tmp/chip8_test_oversized.ch8";
    const size_t over_size = (CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 1;
    uint8_t buf[(CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 1];
    FILE *f = fopen(path, "wb");

    cr_assert_not_null(f);
    memset(buf, 0x99, over_size);
    cr_assert_eq(fwrite(buf, 1, over_size, f), over_size);
    fclose(f);

    chip8_init(&chip8);
    bool loaded = chip8_load_rom(&chip8, path);
    unlink(path);

    cr_assert_not(loaded);
}

Test(chip8_load_rom, fread_short_read_returns_false)
{
    Chip8 chip8;

    chip8_init(&chip8);
    fail_next_fread = true;
    cr_assert_not(chip8_load_rom(&chip8, "roms/test/1-chip8-logo.ch8"));
}
