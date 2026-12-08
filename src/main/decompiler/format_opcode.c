#include "chip8.h"

void chip8_format_opcode(uint16_t opcode, char *buf, size_t size)
{
    if (buf == NULL || size == 0)
        return;

    uint8_t  X   = (opcode & 0x0F00) >> 8;
    uint8_t  Y   = (opcode & 0x00F0) >> 4;
    uint8_t  N   = opcode & 0x000F;
    uint8_t  NN  = opcode & 0x00FF;
    uint16_t NNN = opcode & 0x0FFF;

    switch (opcode & 0xF000) {
        case 0x0000:
            if (opcode == 0x00E0)
                snprintf(buf, size, "clear_screen();");
            else if (opcode == 0x00EE)
                snprintf(buf, size, "return;");
            else
                snprintf(buf, size, "???");
            break;
        case 0x1000:
            snprintf(buf, size, "goto 0x%03X;", NNN);
            break;
        case 0x2000:
            snprintf(buf, size, "call(0x%03X);", NNN);
            break;
        case 0x3000:
            snprintf(buf, size, "if (V%X == 0x%02X) skip;", X, NN);
            break;
        case 0x4000:
            snprintf(buf, size, "if (V%X != 0x%02X) skip;", X, NN);
            break;
        case 0x5000:
            if (N == 0x0)
                snprintf(buf, size, "if (V%X == V%X) skip;", X, Y);
            else
                snprintf(buf, size, "???");
            break;
        case 0x6000:
            snprintf(buf, size, "V%X = 0x%02X;", X, NN);
            break;
        case 0x7000:
            snprintf(buf, size, "V%X += 0x%02X;", X, NN);
            break;
        case 0x8000:
            switch (N) {
                case 0x0: snprintf(buf, size, "V%X = V%X;", X, Y); break;
                case 0x1: snprintf(buf, size, "V%X |= V%X;", X, Y); break;
                case 0x2: snprintf(buf, size, "V%X &= V%X;", X, Y); break;
                case 0x3: snprintf(buf, size, "V%X ^= V%X;", X, Y); break;
                case 0x4: snprintf(buf, size, "V%X += V%X;", X, Y); break;
                case 0x5: snprintf(buf, size, "V%X -= V%X;", X, Y); break;
                case 0x6: snprintf(buf, size, "V%X = V%X >> 1;", X, Y); break;
                case 0x7: snprintf(buf, size, "V%X = V%X - V%X;", X, Y, X); break;
                case 0xE: snprintf(buf, size, "V%X = V%X << 1;", X, Y); break;
                default:  snprintf(buf, size, "???"); break;
            }
            break;
        case 0x9000:
            if (N == 0x0)
                snprintf(buf, size, "if (V%X != V%X) skip;", X, Y);
            else
                snprintf(buf, size, "???");
            break;
        case 0xA000:
            snprintf(buf, size, "I = 0x%03X;", NNN);
            break;
        case 0xB000:
            snprintf(buf, size, "goto 0x%03X + V0;", NNN);
            break;
        case 0xC000:
            snprintf(buf, size, "V%X = rand() & 0x%02X;", X, NN);
            break;
        case 0xD000:
            snprintf(buf, size, "draw(V%X, V%X, %u);", X, Y, N);
            break;
        case 0xE000:
            switch (NN) {
                case 0x9E: snprintf(buf, size, "if (key_pressed(V%X)) skip;", X); break;
                case 0xA1: snprintf(buf, size, "if (!key_pressed(V%X)) skip;", X); break;
                default:   snprintf(buf, size, "???"); break;
            }
            break;
        default:
            switch (NN) {
                case 0x07: snprintf(buf, size, "V%X = delay_timer;", X); break;
                case 0x0A: snprintf(buf, size, "V%X = wait_key();", X); break;
                case 0x15: snprintf(buf, size, "delay_timer = V%X;", X); break;
                case 0x18: snprintf(buf, size, "sound_timer = V%X;", X); break;
                case 0x1E: snprintf(buf, size, "I += V%X;", X); break;
                case 0x29: snprintf(buf, size, "I = font_addr(V%X);", X); break;
                case 0x33: snprintf(buf, size, "bcd(V%X, I);", X); break;
                case 0x55: snprintf(buf, size, "reg_dump(V0..V%X, I);", X); break;
                case 0x65: snprintf(buf, size, "reg_load(V0..V%X, I);", X); break;
                default:   snprintf(buf, size, "???"); break;
            }
            break;
    }
}
