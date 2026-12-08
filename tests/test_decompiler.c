#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "chip8.h"

static void write_temp_rom(const char *path, const uint8_t *data, size_t len)
{
    FILE *f = fopen(path, "wb");

    cr_assert_not_null(f);
    if (len > 0)
        cr_assert_eq(fwrite(data, 1, len, f), len);
    fclose(f);
}

static void read_redirected_stdout(char *buf, size_t buf_size)
{
    fflush(stdout);
    FILE *out = cr_get_redirected_stdout();
    cr_assert_not_null(out);
    size_t n = fread(buf, 1, buf_size - 1, out);
    buf[n] = '\0';
}

Test(decompiler, null_filename_returns_false)
{
    cr_assert_not(chip8_decompile(NULL));
}

Test(decompiler, nonexistent_file_returns_false, .init = cr_redirect_stderr)
{
    cr_assert_not(chip8_decompile("roms/does_not_exist.ch8"));
}

Test(decompiler, directory_returns_false, .init = cr_redirect_stderr)
{
    cr_assert_not(chip8_decompile("roms"));
}

Test(decompiler, oversized_rom_returns_false, .init = cr_redirect_stderr)
{
    const char *path = "/tmp/chip8_dec_oversized.ch8";
    const size_t over_size = (CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 1;
    uint8_t buf[(CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 1];

    memset(buf, 0x00, over_size);
    write_temp_rom(path, buf, over_size);

    bool ok = chip8_decompile(path);
    unlink(path);
    cr_assert_not(ok);
}

Test(decompiler, empty_rom_returns_true_with_no_output, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_empty.ch8";
    char buf[64];

    write_temp_rom(path, NULL, 0);
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_str_eq(buf, "");
}

Test(decompiler, single_byte_rom_prints_data, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_1byte.ch8";
    const uint8_t data[1] = {0xA5};
    char buf[256];

    write_temp_rom(path, data, sizeof(data));
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x200 ---"));
    cr_assert_not_null(strstr(buf, "0x200: A5   -> DATA 0xA5  | #.#..#.# |"));
}

Test(decompiler, all_opcodes_and_unknown_variants, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_all_ops.ch8";
    // Every opcode is reachable via control flow:
    // - Linear block at 0x200..0x24C ends with B24E (jumps to 0x24E)
    // - 0x24E is a jump target calling sub at 0x254, then jumping over data to 0x25C
    // - 0x254..0x257 is a subroutine ending in 00EE
    // - 0x258..0x25B is referenced data (two sprites at 0x258 and 0x25A)
    // - 0x25C is a jump target after data, followed by sub at 0x260 after data
    const uint16_t words[] = {
        // 0x200: 0xxx, 3xxx, 4xxx, 5xxx (valid & invalid), 6xxx, 7xxx
        0x00E0, // 0x200: clear_screen();
        0x0123, // 0x202: ???
        0x3142, // 0x204: if (V1 == 0x42) skip;
        0x4299, // 0x206: if (V2 != 0x99) skip;
        0x5340, // 0x208: if (V3 == V4) skip;
        0x5341, // 0x20A: ???
        0x65AA, // 0x20C: V5 = 0xAA;
        0x7610, // 0x20E: V6 += 0x10;
        // 0x210..0x222: all 8XY* variants + default
        0x8120, // 0x210: V1 = V2;
        0x8121, // 0x212: V1 |= V2;
        0x8122, // 0x214: V1 &= V2;
        0x8123, // 0x216: V1 ^= V2;
        0x8124, // 0x218: V1 += V2;
        0x8125, // 0x21A: V1 -= V2;
        0x8126, // 0x21C: V1 = V2 >> 1;
        0x8127, // 0x21E: V1 = V2 - V1;
        0x812E, // 0x220: V1 = V2 << 1;
        0x812F, // 0x222: ???
        // 0x224..0x232: 9XY* (valid & invalid), ANNN (in-range & out-of-range), CXNN, DXYN
        0x9AB0, // 0x224: if (VA != VB) skip;
        0x9AB1, // 0x226: ???
        0xA258, // 0x228: I = 0x258; (in ROM)
        0xA25A, // 0x22A: I = 0x25A; (in ROM, adjacent sprite)
        0xA050, // 0x22C: I = 0x050; (< 0x200)
        0xAFFF, // 0x22E: I = 0xFFF; (>= end_addr)
        0xC7FF, // 0x230: V7 = rand() & 0xFF;
        0xD895, // 0x232: draw(V8, V9, 5);
        // 0x234..0x238: EX9E, EXA1, EXFF
        0xE19E, // 0x234: if (key_pressed(V1)) skip;
        0xE2A1, // 0x236: if (!key_pressed(V2)) skip;
        0xE3FF, // 0x238: ???
        // 0x23A..0x24C: all FX* variants + default
        0xF007, // 0x23A: V0 = delay_timer;
        0xF10A, // 0x23C: V1 = wait_key();
        0xF215, // 0x23E: delay_timer = V2;
        0xF318, // 0x240: sound_timer = V3;
        0xF41E, // 0x242: I += V4;
        0xF529, // 0x244: I = font_addr(V5);
        0xF633, // 0x246: bcd(V6, I);
        0xF755, // 0x248: reg_dump(V0..V7, I);
        0xF865, // 0x24A: reg_load(V0..V8, I);
        0xF9FF, // 0x24C: ???
        // 0x24E: call sub at 0x200 (sub_200 at start!), call sub at 0x256, jump via BNNN
        0x2200, // 0x24E: call(0x200);
        0x2256, // 0x250: call(0x256);
        0xB254, // 0x252: goto 0x254 + V0;
        // 0x254: loc_254 -> jumps over data to 0x25C
        0x125C, // 0x254: goto 0x25C;
        // 0x256: sub_256 -> return
        0x00EE, // 0x256: return;
        // 0x258..0x25B: unreachable DATA bytes (two sprites)
        0xFF00, // 0x258: DATA 0xFF, 0x00
        0xAA55, // 0x25A: DATA 0xAA, 0x55
        // 0x25C: loc_25C (code after data!) -> calls sub_262 after data, then out-of-range jump
        0x2262, // 0x25C: call(0x262);
        0x1FFF, // 0x25E: goto 0xFFF; (out of bounds >= end_addr)
        // 0x260: 2 bytes of unreferenced data before sub_262
        0x1234, // 0x260: DATA 0x12, 0x34
        // 0x262: sub_262 (subroutine right after data!)
        0x00EE  // 0x262: return;
    };
    uint8_t bytes[sizeof(words)];
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
        bytes[i * 2]     = (uint8_t)(words[i] >> 8);
        bytes[i * 2 + 1] = (uint8_t)(words[i] & 0xFF);
    }

    write_temp_rom(path, bytes, sizeof(bytes));
    bool ok = chip8_decompile(path);
    unlink(path);
    cr_assert(ok);

    char buf[8192];
    read_redirected_stdout(buf, sizeof(buf));

    // Verify labels & sections
    cr_assert_eq(strncmp(buf, "sub_200:\n", 9), 0, "sub_200 at 0x200 should not have leading newline");
    cr_assert_not_null(strstr(buf, "loc_254:\n"));
    cr_assert_not_null(strstr(buf, "\nsub_256:\n"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x258 ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x25A ---"));
    cr_assert_not_null(strstr(buf, "loc_25C:\n"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x260 ---"));
    cr_assert_not_null(strstr(buf, "\nsub_262:\n"));

    // Verify all 34 opcodes & unknown outputs
    cr_assert_not_null(strstr(buf, "0x200: 00E0 -> clear_screen();"));
    cr_assert_not_null(strstr(buf, "0x202: 0123 -> ???"));
    cr_assert_not_null(strstr(buf, "0x204: 3142 -> if (V1 == 0x42) skip;"));
    cr_assert_not_null(strstr(buf, "0x206: 4299 -> if (V2 != 0x99) skip;"));
    cr_assert_not_null(strstr(buf, "0x208: 5340 -> if (V3 == V4) skip;"));
    cr_assert_not_null(strstr(buf, "0x20A: 5341 -> ???"));
    cr_assert_not_null(strstr(buf, "0x20C: 65AA -> V5 = 0xAA;"));
    cr_assert_not_null(strstr(buf, "0x20E: 7610 -> V6 += 0x10;"));
    cr_assert_not_null(strstr(buf, "0x210: 8120 -> V1 = V2;"));
    cr_assert_not_null(strstr(buf, "0x212: 8121 -> V1 |= V2;"));
    cr_assert_not_null(strstr(buf, "0x214: 8122 -> V1 &= V2;"));
    cr_assert_not_null(strstr(buf, "0x216: 8123 -> V1 ^= V2;"));
    cr_assert_not_null(strstr(buf, "0x218: 8124 -> V1 += V2;"));
    cr_assert_not_null(strstr(buf, "0x21A: 8125 -> V1 -= V2;"));
    cr_assert_not_null(strstr(buf, "0x21C: 8126 -> V1 = V2 >> 1;"));
    cr_assert_not_null(strstr(buf, "0x21E: 8127 -> V1 = V2 - V1;"));
    cr_assert_not_null(strstr(buf, "0x220: 812E -> V1 = V2 << 1;"));
    cr_assert_not_null(strstr(buf, "0x222: 812F -> ???"));
    cr_assert_not_null(strstr(buf, "0x224: 9AB0 -> if (VA != VB) skip;"));
    cr_assert_not_null(strstr(buf, "0x226: 9AB1 -> ???"));
    cr_assert_not_null(strstr(buf, "0x228: A258 -> I = 0x258;"));
    cr_assert_not_null(strstr(buf, "0x230: C7FF -> V7 = rand() & 0xFF;"));
    cr_assert_not_null(strstr(buf, "0x232: D895 -> draw(V8, V9, 5);"));
    cr_assert_not_null(strstr(buf, "0x234: E19E -> if (key_pressed(V1)) skip;"));
    cr_assert_not_null(strstr(buf, "0x236: E2A1 -> if (!key_pressed(V2)) skip;"));
    cr_assert_not_null(strstr(buf, "0x238: E3FF -> ???"));
    cr_assert_not_null(strstr(buf, "0x23A: F007 -> V0 = delay_timer;"));
    cr_assert_not_null(strstr(buf, "0x23C: F10A -> V1 = wait_key();"));
    cr_assert_not_null(strstr(buf, "0x23E: F215 -> delay_timer = V2;"));
    cr_assert_not_null(strstr(buf, "0x240: F318 -> sound_timer = V3;"));
    cr_assert_not_null(strstr(buf, "0x242: F41E -> I += V4;"));
    cr_assert_not_null(strstr(buf, "0x244: F529 -> I = font_addr(V5);"));
    cr_assert_not_null(strstr(buf, "0x246: F633 -> bcd(V6, I);"));
    cr_assert_not_null(strstr(buf, "0x248: F755 -> reg_dump(V0..V7, I);"));
    cr_assert_not_null(strstr(buf, "0x24A: F865 -> reg_load(V0..V8, I);"));
    cr_assert_not_null(strstr(buf, "0x24C: F9FF -> ???"));
    cr_assert_not_null(strstr(buf, "0x24E: 2200 -> call(0x200);"));
    cr_assert_not_null(strstr(buf, "0x252: B254 -> goto 0x254 + V0;"));
    cr_assert_not_null(strstr(buf, "0x254: 125C -> goto 0x25C;"));
    cr_assert_not_null(strstr(buf, "0x256: 00EE -> return;"));
    cr_assert_not_null(strstr(buf, "0x258: FF   -> DATA 0xFF  | ######## |"));
    cr_assert_not_null(strstr(buf, "0x259: 00   -> DATA 0x00  | ........ |"));
    cr_assert_not_null(strstr(buf, "0x25A: AA   -> DATA 0xAA  | #.#.#.#. |"));
    cr_assert_not_null(strstr(buf, "0x25B: 55   -> DATA 0x55  | .#.#.#.# |"));
}

Test(decompiler, ibm_logo_separates_code_and_sprites, .init = cr_redirect_stdout)
{
    char buf[16384];

    cr_assert(chip8_decompile("roms/test/2-ibm-logo.ch8"));
    read_redirected_stdout(buf, sizeof(buf));

    cr_assert_not_null(strstr(buf, "0x200: 00E0 -> clear_screen();"));
    cr_assert_not_null(strstr(buf, "loc_228:\n0x228: 1228 -> goto 0x228;"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x22A ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x239 ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x248 ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x257 ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x266 ---"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x275 ---"));
    cr_assert_null(strstr(buf, "???"), "IBM logo should not decode sprite data as unknown opcodes");
}

Test(decompiler, all_bundled_roms_succeed, .init = cr_redirect_stdout)
{
    const char *roms[] = {
        "roms/jeu/Tetris.ch8",
        "roms/test/1-chip8-logo.ch8",
        "roms/test/2-ibm-logo.ch8",
        "roms/test/3-corax+.ch8",
        "roms/test/4-flags.ch8",
        "roms/test/5-quirks.ch8",
        "roms/test/6-keypad.ch8",
        "roms/test/7-beep.ch8"
    };

    for (size_t i = 0; i < sizeof(roms) / sizeof(roms[0]); i++)
        cr_assert(chip8_decompile(roms[i]), "Failed to decompile %s", roms[i]);
}

Test(decompiler, out_of_bounds_jumps_and_calls_are_safe, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_oob.ch8";
    const uint8_t data[] = {
        0x21, 0x00, // 0x200: call(0x100); (< 0x200)
        0x2F, 0xFF, // 0x202: call(0xFFF); (>= end_addr)
        0x30, 0x00, // 0x204: if (V0 == 0x00) skip;
        0x11, 0x00, // 0x206: goto 0x100; (< 0x200)
        0xB0, 0x50  // 0x208: goto 0x050 + V0; (< 0x200)
    };
    char buf[1024];

    write_temp_rom(path, data, sizeof(data));
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_not_null(strstr(buf, "0x200: 2100 -> call(0x100);"));
    cr_assert_not_null(strstr(buf, "0x202: 2FFF -> call(0xFFF);"));
    cr_assert_not_null(strstr(buf, "0x206: 1100 -> goto 0x100;"));
    cr_assert_not_null(strstr(buf, "0x208: B050 -> goto 0x050 + V0;"));
}

Test(decompiler, odd_aligned_code_after_odd_sprite, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_odd_align.ch8";
    const uint8_t data[] = {
        0xA2, 0x04, // 0x200: I = 0x204;
        0x12, 0x07, // 0x202: goto 0x207; (odd address!)
        0xFF, 0x81, 0xFF, // 0x204..0x206: 3-byte sprite
        0x00, 0xE0, // 0x207: clear_screen();
        0x00, 0xEE  // 0x209: return;
    };
    char buf[1024];

    write_temp_rom(path, data, sizeof(data));
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x204 ---"));
    cr_assert_not_null(strstr(buf, "0x205: 81   -> DATA 0x81  | #......# |"));
    cr_assert_not_null(strstr(buf, "loc_207:\n0x207: 00E0 -> clear_screen();"));
    cr_assert_not_null(strstr(buf, "0x209: 00EE -> return;"));
}

Test(decompiler, trailing_odd_byte_after_code, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_trailing_odd.ch8";
    const uint8_t data[] = {0x00, 0xE0, 0x3C};
    char buf[512];

    write_temp_rom(path, data, sizeof(data));
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_not_null(strstr(buf, "0x200: 00E0 -> clear_screen();"));
    cr_assert_not_null(strstr(buf, "; --- DATA 0x202 ---"));
    cr_assert_not_null(strstr(buf, "0x202: 3C   -> DATA 0x3C  | ..####.. |"));
}

Test(decompiler, skip_over_jump_preserves_both_paths, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_skip_jump.ch8";
    const uint8_t data[] = {
        0x30, 0x00, // 0x200: if (V0 == 0x00) skip;
        0x12, 0x08, // 0x202: goto 0x208;
        0x60, 0x01, // 0x204: V0 = 0x01;
        0x00, 0xEE, // 0x206: return;
        0x60, 0x02, // 0x208: V0 = 0x02;
        0x00, 0xEE  // 0x20A: return;
    };
    char buf[1024];

    write_temp_rom(path, data, sizeof(data));
    bool ok = chip8_decompile(path);
    unlink(path);

    cr_assert(ok);
    read_redirected_stdout(buf, sizeof(buf));
    cr_assert_not_null(strstr(buf, "0x204: 6001 -> V0 = 0x01;"));
    cr_assert_not_null(strstr(buf, "loc_208:\n0x208: 6002 -> V0 = 0x02;"));
}

Test(decompiler, max_size_rom_succeeds, .init = cr_redirect_stdout)
{
    const char *path = "/tmp/chip8_dec_max.ch8";
    const size_t max_size = CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR;
    uint8_t buf[CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR];

    memset(buf, 0x00, max_size);
    buf[0] = 0x12;
    buf[1] = 0x00; // infinite loop at 0x200 -> rest is DATA
    write_temp_rom(path, buf, max_size);

    bool ok = chip8_decompile(path);
    unlink(path);
    cr_assert(ok);
}
