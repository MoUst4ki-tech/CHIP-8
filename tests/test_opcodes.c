#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include "chip8.h"

static void put_opcode(Chip8 *chip8, uint16_t addr, uint16_t opcode)
{
    chip8->memory[addr] = (opcode >> 8) & 0xFF;
    chip8->memory[addr + 1] = opcode & 0xFF;
}

static void run_opcode(Chip8 *chip8, uint16_t opcode)
{
    put_opcode(chip8, chip8->pc, opcode);
    chip8_cycle(chip8);
}

Test(opcodes, op_00E0_clears_display)
{
    Chip8 c;

    chip8_init(&c);
    memset(c.display, 1, sizeof(c.display));
    run_opcode(&c, 0x00E0);
    for (int i = 0; i < CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT; i++)
        cr_assert_eq(c.display[i], 0);
}

Test(opcodes, op_2NNN_and_00EE_call_and_return)
{
    Chip8 c;

    chip8_init(&c);
    run_opcode(&c, 0x2300);
    cr_assert_eq(c.pc, 0x300);
    cr_assert_eq(c.sp, 1);
    cr_assert_eq(c.stack[0], 0x202);

    run_opcode(&c, 0x2400);
    cr_assert_eq(c.pc, 0x400);
    cr_assert_eq(c.sp, 2);

    run_opcode(&c, 0x00EE);
    cr_assert_eq(c.pc, 0x302);
    cr_assert_eq(c.sp, 1);

    run_opcode(&c, 0x00EE);
    cr_assert_eq(c.pc, 0x202);
    cr_assert_eq(c.sp, 0);
}

Test(opcodes, op_00EE_stack_underflow_is_safe)
{
    Chip8 c;

    chip8_init(&c);
    run_opcode(&c, 0x00EE);
    cr_assert_eq(c.sp, 0, "sp should not underflow below 0 (got %u)", c.sp);
}

Test(opcodes, op_2NNN_stack_overflow_is_safe)
{
    Chip8 c;

    chip8_init(&c);
    c.delay_timer = 0x55;
    for (int i = 0; i < CHIP8_STACK_SIZE + 2; i++) {
        c.pc = 0x200;
        run_opcode(&c, 0x2300);
    }
    cr_assert_eq(c.sp, CHIP8_STACK_SIZE,
                 "sp should stay capped at %d (got %u)",
                 CHIP8_STACK_SIZE, c.sp);
    cr_assert_eq(c.delay_timer, 0x55,
                 "stack overflow must not corrupt adjacent fields");
}

Test(opcodes, op_1NNN_jump)
{
    Chip8 c;

    chip8_init(&c);
    run_opcode(&c, 0x1ABC);
    cr_assert_eq(c.pc, 0xABC);
}

Test(opcodes, op_3XNN_4XNN_5XY0_9XY0_skips)
{
    Chip8 c;

    chip8_init(&c);
    c.V[1] = 0x42;
    c.V[2] = 0x42;
    c.V[3] = 0x10;

    run_opcode(&c, 0x3142); // V1 == 0x42 -> skip
    cr_assert_eq(c.pc, 0x204);
    run_opcode(&c, 0x3100); // V1 != 0x00 -> no skip
    cr_assert_eq(c.pc, 0x206);

    run_opcode(&c, 0x4100); // V1 != 0x00 -> skip
    cr_assert_eq(c.pc, 0x20A);
    run_opcode(&c, 0x4142); // V1 == 0x42 -> no skip
    cr_assert_eq(c.pc, 0x20C);

    run_opcode(&c, 0x5120); // V1 == V2 -> skip
    cr_assert_eq(c.pc, 0x210);
    run_opcode(&c, 0x5130); // V1 != V3 -> no skip
    cr_assert_eq(c.pc, 0x212);

    run_opcode(&c, 0x9130); // V1 != V3 -> skip
    cr_assert_eq(c.pc, 0x216);
    run_opcode(&c, 0x9120); // V1 == V2 -> no skip
    cr_assert_eq(c.pc, 0x218);
}

Test(opcodes, op_6XNN_and_7XNN_set_and_add_wrap)
{
    Chip8 c;

    chip8_init(&c);
    c.V[0xF] = 1;
    run_opcode(&c, 0x60FE);
    cr_assert_eq(c.V[0], 0xFE);

    run_opcode(&c, 0x7005); // wraps to 0x03, must not alter VF
    cr_assert_eq(c.V[0], 0x03);
    cr_assert_eq(c.V[0xF], 1);
}

Test(opcodes, op_8XY0_8XY1_8XY2_8XY3_logic_and_vf_reset)
{
    Chip8 c;

    chip8_init(&c);
    c.V[1] = 0xF0;
    c.V[2] = 0x3C;

    run_opcode(&c, 0x8010);
    cr_assert_eq(c.V[0], 0xF0);

    c.V[0xF] = 1;
    run_opcode(&c, 0x8021); // OR + VF reset
    cr_assert_eq(c.V[0], 0xFC);
    cr_assert_eq(c.V[0xF], 0);

    c.V[0xF] = 1;
    run_opcode(&c, 0x8022); // AND + VF reset
    cr_assert_eq(c.V[0], 0x3C);
    cr_assert_eq(c.V[0xF], 0);

    c.V[0xF] = 1;
    run_opcode(&c, 0x8013); // XOR + VF reset
    cr_assert_eq(c.V[0], 0xCC);
    cr_assert_eq(c.V[0xF], 0);
}

Test(opcodes, op_8XY4_8XY5_8XY7_arithmetic_and_flags)
{
    Chip8 c;

    chip8_init(&c);
    c.V[0] = 200;
    c.V[1] = 100;
    run_opcode(&c, 0x8014); // 300 -> 44, carry=1
    cr_assert_eq(c.V[0], 44);
    cr_assert_eq(c.V[0xF], 1);

    c.V[0] = 10;
    c.V[1] = 20;
    run_opcode(&c, 0x8014); // 30, carry=0
    cr_assert_eq(c.V[0], 30);
    cr_assert_eq(c.V[0xF], 0);

    c.V[0] = 20;
    c.V[1] = 20;
    run_opcode(&c, 0x8015); // 0, no borrow -> VF=1
    cr_assert_eq(c.V[0], 0);
    cr_assert_eq(c.V[0xF], 1);

    c.V[0] = 5;
    c.V[1] = 10;
    run_opcode(&c, 0x8015); // -5 -> 251, borrow -> VF=0
    cr_assert_eq(c.V[0], 251);
    cr_assert_eq(c.V[0xF], 0);

    c.V[0] = 10;
    c.V[1] = 25;
    run_opcode(&c, 0x8017); // V1 - V0 = 15, VF=1
    cr_assert_eq(c.V[0], 15);
    cr_assert_eq(c.V[0xF], 1);

    c.V[0] = 30;
    c.V[1] = 10;
    run_opcode(&c, 0x8017); // V1 - V0 = -20 -> 236, VF=0
    cr_assert_eq(c.V[0], 236);
    cr_assert_eq(c.V[0xF], 0);
}

Test(opcodes, op_8XY6_and_8XYE_cosmac_vip_shifting)
{
    Chip8 c;

    chip8_init(&c);
    c.V[0] = 0x00;
    c.V[1] = 0x05; // 0000 0101
    run_opcode(&c, 0x8016); // V0 = V1 >> 1 = 2, VF = 1
    cr_assert_eq(c.V[0], 0x02);
    cr_assert_eq(c.V[0xF], 1);

    c.V[1] = 0x81; // 1000 0001
    run_opcode(&c, 0x801E); // V0 = V1 << 1 = 2, VF = 1
    cr_assert_eq(c.V[0], 0x02);
    cr_assert_eq(c.V[0xF], 1);

    c.V[1] = 0x40;
    run_opcode(&c, 0x801E); // V0 = 0x80, VF = 0
    cr_assert_eq(c.V[0], 0x80);
    cr_assert_eq(c.V[0xF], 0);
}

Test(opcodes, op_ANNN_BNNN_CXNN)
{
    Chip8 c;

    chip8_init(&c);
    run_opcode(&c, 0xA345);
    cr_assert_eq(c.I, 0x345);

    c.V[0] = 0x10;
    run_opcode(&c, 0xB300);
    cr_assert_eq(c.pc, 0x310);

    run_opcode(&c, 0xC200); // mask 0x00 -> always 0
    cr_assert_eq(c.V[2], 0);

    run_opcode(&c, 0xC20F); // mask 0x0F -> upper nibble must be 0
    cr_assert_eq(c.V[2] & 0xF0, 0);
}

Test(opcodes, op_DXYN_draw_collision_wrap_and_clipping)
{
    Chip8 c;

    chip8_init(&c);
    c.I = 0x300;
    c.memory[0x300] = 0xFF; // 8 lit pixels
    c.V[0] = 60;            // x = 60 -> last 4 pixels should clip (no wrap)
    c.V[1] = 31;            // y = 31

    run_opcode(&c, 0xD011);
    cr_assert_eq(c.draw_flag, true);
    cr_assert_eq(c.V[0xF], 0);
    for (int px = 60; px < 64; px++)
        cr_assert_eq(c.display[31 * CHIP8_DISPLAY_WIDTH + px], 1);
    for (int px = 0; px < 4; px++)
        cr_assert_eq(c.display[31 * CHIP8_DISPLAY_WIDTH + px], 0);

    // Draw same sprite again -> XOR erases & sets VF = 1
    c.draw_flag = false;
    run_opcode(&c, 0xD011);
    cr_assert_eq(c.draw_flag, true);
    cr_assert_eq(c.V[0xF], 1);
    for (int px = 60; px < 64; px++)
        cr_assert_eq(c.display[31 * CHIP8_DISPLAY_WIDTH + px], 0);

    // Starting coordinate >= 64 wraps modulo 64
    c.V[0] = 66; // 66 % 64 == 2
    c.V[1] = 33; // 33 % 32 == 1
    run_opcode(&c, 0xD011);
    cr_assert_eq(c.display[1 * CHIP8_DISPLAY_WIDTH + 2], 1);
}

Test(opcodes, op_EX9E_and_EXA1_keypad_skips)
{
    Chip8 c;

    chip8_init(&c);
    c.V[0] = 0x0B;
    c.keypad[0x0B] = 1;

    run_opcode(&c, 0xE09E); // key pressed -> skip
    cr_assert_eq(c.pc, 0x204);
    run_opcode(&c, 0xE0A1); // key pressed -> no skip
    cr_assert_eq(c.pc, 0x206);

    c.keypad[0x0B] = 0;
    run_opcode(&c, 0xE09E); // key released -> no skip
    cr_assert_eq(c.pc, 0x208);
    run_opcode(&c, 0xE0A1); // key released -> skip
    cr_assert_eq(c.pc, 0x20C);
}

Test(opcodes, op_FX0A_waits_for_press_and_release)
{
    Chip8 c;

    chip8_init(&c);
    put_opcode(&c, 0x200, 0xF30A);

    // No key pressed -> stays at 0x200
    chip8_cycle(&c);
    cr_assert_eq(c.pc, 0x200);
    cr_assert_eq(c.waiting_key, -1);

    // Key 0x7 pressed & held -> captures key, still stays at 0x200
    c.keypad[0x7] = 1;
    chip8_cycle(&c);
    cr_assert_eq(c.pc, 0x200);
    cr_assert_eq(c.waiting_key, 0x7);

    chip8_cycle(&c);
    cr_assert_eq(c.pc, 0x200);

    // Key 0x7 released -> stores 0x7 in V3 and advances PC
    c.keypad[0x7] = 0;
    chip8_cycle(&c);
    cr_assert_eq(c.pc, 0x202);
    cr_assert_eq(c.V[3], 0x7);
    cr_assert_eq(c.waiting_key, -1);
}

Test(opcodes, op_F_timers_memory_bcd_and_font)
{
    Chip8 c;

    chip8_init(&c);
    c.V[0] = 0x15;
    run_opcode(&c, 0xF015); // delay_timer = V0
    cr_assert_eq(c.delay_timer, 0x15);

    run_opcode(&c, 0xF107); // V1 = delay_timer
    cr_assert_eq(c.V[1], 0x15);

    run_opcode(&c, 0xF018); // sound_timer = V0
    cr_assert_eq(c.sound_timer, 0x15);

    c.I = 0x300;
    run_opcode(&c, 0xF01E); // I += V0
    cr_assert_eq(c.I, 0x315);

    c.V[2] = 0x2A; // low nibble 0xA -> font addr 0x50 + 10*5
    run_opcode(&c, 0xF229);
    cr_assert_eq(c.I, CHIP8_FONTSET_ADDR + 0xA * 5);

    // BCD: 254 -> 2, 5, 4
    c.I = 0x400;
    c.V[4] = 254;
    run_opcode(&c, 0xF433);
    cr_assert_eq(c.memory[0x400], 2);
    cr_assert_eq(c.memory[0x401], 5);
    cr_assert_eq(c.memory[0x402], 4);

    // FX55 + Memory quirk (I += X + 1)
    c.I = 0x500;
    c.V[0] = 0x11;
    c.V[1] = 0x22;
    c.V[2] = 0x33;
    run_opcode(&c, 0xF255);
    cr_assert_eq(c.memory[0x500], 0x11);
    cr_assert_eq(c.memory[0x501], 0x22);
    cr_assert_eq(c.memory[0x502], 0x33);
    cr_assert_eq(c.I, 0x503);

    // FX65 + Memory quirk (I += X + 1)
    c.V[0] = 0;
    c.V[1] = 0;
    c.V[2] = 0;
    c.I = 0x500;
    run_opcode(&c, 0xF265);
    cr_assert_eq(c.V[0], 0x11);
    cr_assert_eq(c.V[1], 0x22);
    cr_assert_eq(c.V[2], 0x33);
    cr_assert_eq(c.I, 0x503);
}

Test(opcodes, unknown_opcodes_do_not_crash, .init = cr_redirect_stdout)
{
    Chip8 c;

    chip8_init(&c);
    run_opcode(&c, 0x00FF);
    run_opcode(&c, 0x8008);
    run_opcode(&c, 0xE000);
    run_opcode(&c, 0xF099);
    cr_assert_eq(c.pc, CHIP8_ROM_START_ADDR + 8);
}

Test(opcodes, pc_out_of_bounds_is_safe)
{
    Chip8 c;

    chip8_init(&c);
    c.pc = CHIP8_MEMORY_SIZE - 1;
    chip8_cycle(&c);
    cr_assert_lt(c.pc, CHIP8_MEMORY_SIZE,
                 "pc should stay within memory bounds (got %u)", c.pc);
}

Test(opcodes, null_chip8_cycle_is_safe)
{
    chip8_cycle(NULL);
    cr_assert(true);
}

Test(integration, rom_7_beep_sos_and_manual_mode)
{
    Chip8 c;

    chip8_init(&c);
    cr_assert(chip8_load_rom(&c, "roms/test/7-beep.ch8"));

    // Run 30 frames with no key pressed: SOS must trigger sound_timer > 0 and 0
    int beep_frames = 0;
    int silent_frames = 0;
    for (int f = 0; f < 30; f++) {
        for (int i = 0; i < CHIP8_CYCLES_PER_FRAME; i++) {
            chip8_cycle(&c);
            if (c.draw_flag) {
                c.draw_flag = false;
                break;
            }
        }
        if (c.sound_timer > 0)
            beep_frames++;
        else
            silent_frames++;
        if (c.delay_timer > 0)
            c.delay_timer--;
        if (c.sound_timer > 0)
            c.sound_timer--;
    }
    cr_assert_gt(beep_frames, 0);
    cr_assert_gt(silent_frames, 0);

    // Switch to manual mode with key 0xB: beep while held, silence on release
    c.keypad[0xB] = 1;
    for (int f = 0; f < 10; f++) {
        for (int i = 0; i < CHIP8_CYCLES_PER_FRAME; i++) {
            chip8_cycle(&c);
            if (c.draw_flag) {
                c.draw_flag = false;
                break;
            }
        }
        if (c.delay_timer > 0)
            c.delay_timer--;
        if (c.sound_timer > 0)
            c.sound_timer--;
    }
    cr_assert_gt(c.sound_timer, 0);

    c.keypad[0xB] = 0;
    for (int f = 0; f < 5; f++) {
        for (int i = 0; i < CHIP8_CYCLES_PER_FRAME; i++) {
            chip8_cycle(&c);
            if (c.draw_flag) {
                c.draw_flag = false;
                break;
            }
        }
        if (c.delay_timer > 0)
            c.delay_timer--;
        if (c.sound_timer > 0)
            c.sound_timer--;
    }
    cr_assert_eq(c.sound_timer, 0);
}
