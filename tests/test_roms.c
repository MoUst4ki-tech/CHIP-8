#include <criterion/criterion.h>
#include "chip8.h"

static void step_frames(Chip8 *c, int frames)
{
    for (int f = 0; f < frames; f++) {
        for (int i = 0; i < CHIP8_CYCLES_PER_FRAME; i++) {
            chip8_cycle(c);
            if (c->draw_flag) {
                c->draw_flag = false;
                break;
            }
        }
        if (c->delay_timer > 0)
            c->delay_timer--;
        if (c->sound_timer > 0)
            c->sound_timer--;
    }
}

static uint32_t fnv1a_display(const Chip8 *c)
{
    uint32_t h = 2166136261u;

    for (int i = 0; i < CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT; i++) {
        h ^= c->display[i];
        h *= 16777619u;
    }
    return h;
}

static int count_lit_pixels(const Chip8 *c)
{
    int count = 0;

    for (int i = 0; i < CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT; i++)
        count += c->display[i] ? 1 : 0;
    return count;
}

static bool has_checkmark_at(const Chip8 *c, int x, int y)
{
    static const uint8_t pat[3][3] = {
        {1, 0, 1},
        {1, 1, 0},
        {1, 0, 0}
    };

    for (int dy = 0; dy < 3; dy++) {
        for (int dx = 0; dx < 3; dx++) {
            if (c->display[(y + dy) * CHIP8_DISPLAY_WIDTH + (x + dx)] != pat[dy][dx])
                return false;
        }
    }
    return true;
}

static void press_and_release(Chip8 *c, int key, int hold_frames, int wait_frames)
{
    c->keypad[key] = 1;
    step_frames(c, hold_frames);
    c->keypad[key] = 0;
    step_frames(c, wait_frames);
}

static void get_keypad_cell_origin(int key, int *x0, int *y0)
{
    static const int layout[16][2] = {
        [0x1] = {0, 0}, [0x2] = {1, 0}, [0x3] = {2, 0}, [0xC] = {3, 0},
        [0x4] = {0, 1}, [0x5] = {1, 1}, [0x6] = {2, 1}, [0xD] = {3, 1},
        [0x7] = {0, 2}, [0x8] = {1, 2}, [0x9] = {2, 2}, [0xE] = {3, 2},
        [0xA] = {0, 3}, [0x0] = {1, 3}, [0xB] = {2, 3}, [0xF] = {3, 3}
    };

    *x0 = 16 + layout[key][0] * 8;
    *y0 = 2 + layout[key][1] * 7;
}

Test(roms, rom_1_chip8_logo)
{
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/1-chip8-logo.ch8"));
    step_frames(&c, 200);
    cr_assert_eq(count_lit_pixels(&c), 520);
    cr_assert_eq(fnv1a_display(&c), 0x2C968A81u);
}

Test(roms, rom_2_ibm_logo)
{
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/2-ibm-logo.ch8"));
    step_frames(&c, 200);
    cr_assert_eq(count_lit_pixels(&c), 230);
    cr_assert_eq(fnv1a_display(&c), 0xF488FEC5u);
}

Test(roms, rom_3_corax_all_25_opcodes)
{
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/3-corax+.ch8"));
    step_frames(&c, 300);

    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            int x = 8 + col * 13;
            int y = 2 + row * 5;
            cr_assert(has_checkmark_at(&c, x, y),
                      "Corax+ test (%d,%d) did not show OK checkmark", col, row);
        }
    }
    cr_assert_eq(fnv1a_display(&c), 0x1A4FAE7Eu);
}

Test(roms, rom_4_flags_all_47_cases)
{
    static const int checks[47][2] = {
        {27, 1}, {31, 1}, {35, 1},
        {49, 1}, {53, 1}, {57, 1},
        {5, 6}, {9, 6}, {13, 6},
        {27, 6}, {31, 6}, {35, 6}, {39, 6},
        {49, 6}, {53, 6}, {57, 6}, {61, 6},
        {5, 11}, {9, 11}, {13, 11},
        {27, 11}, {31, 11}, {35, 11}, {39, 11},
        {49, 11}, {53, 11}, {57, 11},
        {27, 17}, {31, 17}, {35, 17}, {39, 17},
        {49, 17}, {53, 17}, {57, 17}, {61, 17},
        {5, 22}, {9, 22}, {13, 22},
        {27, 22}, {31, 22}, {35, 22}, {39, 22},
        {49, 22}, {53, 22}, {57, 22},
        {31, 28}, {35, 28}
    };
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/4-flags.ch8"));
    step_frames(&c, 300);

    for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
        cr_assert(has_checkmark_at(&c, checks[i][0], checks[i][1]),
                  "Flags test #%zu at (%d,%d) failed",
                  i, checks[i][0], checks[i][1]);
    }
    cr_assert_eq(fnv1a_display(&c), 0xCB36BB7Au);
}

Test(roms, rom_5_quirks_chip8_all_6_quirks)
{
    static const char *quirk_names[6] = {
        "VF RESET", "MEMORY", "DISP.WAIT", "CLIPPING", "SHIFTING", "JUMPING"
    };
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/5-quirks.ch8"));
    step_frames(&c, 150);
    press_and_release(&c, 0x1, 5, 600);

    for (int i = 0; i < 6; i++) {
        cr_assert(has_checkmark_at(&c, 59, 2 + i * 5),
                  "Quirk '%s' did not pass in CHIP-8 mode", quirk_names[i]);
    }
    cr_assert_eq(fnv1a_display(&c), 0x42B162E9u);
}

Test(roms, rom_6_keypad_mode1_ex9e_all_16_keys)
{
    Chip8 c;
    uint8_t base[CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT];

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/6-keypad.ch8"));
    step_frames(&c, 150);
    press_and_release(&c, 0x1, 5, 100);
    memcpy(base, c.display, sizeof(base));

    for (int k = 0; k < 16; k++) {
        int x0 = 0;
        int y0 = 0;
        int diffs = 0;

        get_keypad_cell_origin(k, &x0, &y0);
        c.keypad[k] = 1;
        step_frames(&c, 40);
        for (int y = 0; y < CHIP8_DISPLAY_HEIGHT; y++) {
            for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) {
                int idx = y * CHIP8_DISPLAY_WIDTH + x;
                if (c.display[idx] != base[idx]) {
                    cr_assert(x >= x0 && x < x0 + 7 && y >= y0 && y < y0 + 6,
                              "EX9E key 0x%X modified unexpected pixel (%d,%d)",
                              k, x, y);
                    diffs++;
                }
            }
        }
        cr_assert_eq(diffs, 42, "EX9E key 0x%X should highlight 42 pixels", k);

        c.keypad[k] = 0;
        step_frames(&c, 40);
        cr_assert_eq(memcmp(c.display, base, sizeof(base)), 0,
                     "EX9E key 0x%X did not un-highlight on release", k);
    }
}

Test(roms, rom_6_keypad_mode2_exa1_all_16_keys)
{
    Chip8 c;
    uint8_t base[CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT];

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/6-keypad.ch8"));
    step_frames(&c, 150);
    press_and_release(&c, 0x2, 5, 100);
    memcpy(base, c.display, sizeof(base));

    for (int k = 0; k < 16; k++) {
        int x0 = 0;
        int y0 = 0;
        int diffs = 0;

        get_keypad_cell_origin(k, &x0, &y0);
        c.keypad[k] = 1;
        step_frames(&c, 40);
        for (int y = 0; y < CHIP8_DISPLAY_HEIGHT; y++) {
            for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) {
                int idx = y * CHIP8_DISPLAY_WIDTH + x;
                if (c.display[idx] != base[idx]) {
                    cr_assert(x >= x0 && x < x0 + 7 && y >= y0 && y < y0 + 6,
                              "EXA1 key 0x%X modified unexpected pixel (%d,%d)",
                              k, x, y);
                    diffs++;
                }
            }
        }
        cr_assert_eq(diffs, 42, "EXA1 key 0x%X should un-highlight 42 pixels", k);

        c.keypad[k] = 0;
        step_frames(&c, 40);
        cr_assert_eq(memcmp(c.display, base, sizeof(base)), 0,
                     "EXA1 key 0x%X did not re-highlight on release", k);
    }
}

Test(roms, rom_6_keypad_mode3_fx0a_all_16_keys)
{
    for (int k = 0; k < 16; k++) {
        Chip8 c;
        uint32_t before;
        uint32_t during;

        chip8_init(&c);
        cr_assert(chip8_load_rom(&c, "roms/test/6-keypad.ch8"));
        step_frames(&c, 150);
        press_and_release(&c, 0x3, 5, 100);
        before = fnv1a_display(&c);

        c.keypad[k] = 1;
        step_frames(&c, 20);
        during = fnv1a_display(&c);
        cr_assert_eq(during, before,
                     "FX0A key 0x%X must wait for key release", k);

        c.keypad[k] = 0;
        step_frames(&c, 50);
        cr_assert(has_checkmark_at(&c, 30, 9),
                  "FX0A key 0x%X did not display OK checkmark after release", k);
    }
}

Test(roms, rom_7_beep_sos_and_manual_mode)
{
    Chip8 c;
    int beep_frames = 0;
    int silent_frames = 0;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/7-beep.ch8"));

    for (int f = 0; f < 30; f++) {
        step_frames(&c, 1);
        if (c.sound_timer > 0)
            beep_frames++;
        else
            silent_frames++;
    }
    cr_assert_gt(count_lit_pixels(&c), 0);
    cr_assert_gt(beep_frames, 0);
    cr_assert_gt(silent_frames, 0);

    c.keypad[0xB] = 1;
    step_frames(&c, 10);
    cr_assert_gt(c.sound_timer, 0);

    c.keypad[0xB] = 0;
    step_frames(&c, 5);
    cr_assert_eq(c.sound_timer, 0);
}
