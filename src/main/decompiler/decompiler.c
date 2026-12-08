#include "chip8.h"

static void print_opcode(uint16_t opcode)
{
    uint8_t  X   = (opcode & 0x0F00) >> 8;
    uint8_t  Y   = (opcode & 0x00F0) >> 4;
    uint8_t  N   = opcode & 0x000F;
    uint8_t  NN  = opcode & 0x00FF;
    uint16_t NNN = opcode & 0x0FFF;

    switch (opcode & 0xF000) {
        case 0x0000:
            if (opcode == 0x00E0)
                printf("clear_screen();\n");
            else if (opcode == 0x00EE)
                printf("return;\n");
            else
                printf("???\n");
            break;
        case 0x1000:
            printf("goto 0x%03X;\n", NNN);
            break;
        case 0x2000:
            printf("call(0x%03X);\n", NNN);
            break;
        case 0x3000:
            printf("if (V%X == 0x%02X) skip;\n", X, NN);
            break;
        case 0x4000:
            printf("if (V%X != 0x%02X) skip;\n", X, NN);
            break;
        case 0x5000:
            if (N == 0x0)
                printf("if (V%X == V%X) skip;\n", X, Y);
            else
                printf("???\n");
            break;
        case 0x6000:
            printf("V%X = 0x%02X;\n", X, NN);
            break;
        case 0x7000:
            printf("V%X += 0x%02X;\n", X, NN);
            break;
        case 0x8000:
            switch (N) {
                case 0x0:
                    printf("V%X = V%X;\n", X, Y);
                    break;
                case 0x1:
                    printf("V%X |= V%X;\n", X, Y);
                    break;
                case 0x2:
                    printf("V%X &= V%X;\n", X, Y);
                    break;
                case 0x3:
                    printf("V%X ^= V%X;\n", X, Y);
                    break;
                case 0x4:
                    printf("V%X += V%X;\n", X, Y);
                    break;
                case 0x5:
                    printf("V%X -= V%X;\n", X, Y);
                    break;
                case 0x6:
                    printf("V%X = V%X >> 1;\n", X, Y);
                    break;
                case 0x7:
                    printf("V%X = V%X - V%X;\n", X, Y, X);
                    break;
                case 0xE:
                    printf("V%X = V%X << 1;\n", X, Y);
                    break;
                default:
                    printf("???\n");
                    break;
            }
            break;
        case 0x9000:
            if (N == 0x0)
                printf("if (V%X != V%X) skip;\n", X, Y);
            else
                printf("???\n");
            break;
        case 0xA000:
            printf("I = 0x%03X;\n", NNN);
            break;
        case 0xB000:
            printf("goto 0x%03X + V0;\n", NNN);
            break;
        case 0xC000:
            printf("V%X = rand() & 0x%02X;\n", X, NN);
            break;
        case 0xD000:
            printf("draw(V%X, V%X, %u);\n", X, Y, N);
            break;
        case 0xE000:
            switch (NN) {
                case 0x9E:
                    printf("if (key_pressed(V%X)) skip;\n", X);
                    break;
                case 0xA1:
                    printf("if (!key_pressed(V%X)) skip;\n", X);
                    break;
                default:
                    printf("???\n");
                    break;
            }
            break;
        default:
            switch (NN) {
                case 0x07:
                    printf("V%X = delay_timer;\n", X);
                    break;
                case 0x0A:
                    printf("V%X = wait_key();\n", X);
                    break;
                case 0x15:
                    printf("delay_timer = V%X;\n", X);
                    break;
                case 0x18:
                    printf("sound_timer = V%X;\n", X);
                    break;
                case 0x1E:
                    printf("I += V%X;\n", X);
                    break;
                case 0x29:
                    printf("I = font_addr(V%X);\n", X);
                    break;
                case 0x33:
                    printf("bcd(V%X, I);\n", X);
                    break;
                case 0x55:
                    printf("reg_dump(V0..V%X, I);\n", X);
                    break;
                case 0x65:
                    printf("reg_load(V0..V%X, I);\n", X);
                    break;
                default:
                    printf("???\n");
                    break;
            }
            break;
    }
}

static void print_data_byte(uint16_t addr, uint8_t byte)
{
    char pixels[9];

    for (int bit = 0; bit < 8; bit++)
        pixels[bit] = (byte & (0x80 >> bit)) ? '#' : '.';
    pixels[8] = '\0';
    printf("0x%03X: %02X   -> DATA 0x%02X  | %s |\n", addr, byte, byte, pixels);
}

static void push_addr(uint16_t addr, uint16_t end_addr, bool *is_code,
                      uint16_t *stack, size_t *top)
{
    if (addr >= CHIP8_ROM_START_ADDR && addr + 1 < end_addr && !is_code[addr]) {
        is_code[addr] = true;
        stack[(*top)++] = addr;
    }
}

static void mark_if_in_rom(uint16_t addr, uint16_t end_addr, bool *flags)
{
    if (addr >= CHIP8_ROM_START_ADDR && addr < end_addr)
        flags[addr] = true;
}

static void trace_control_flow(const uint8_t *mem, uint16_t end_addr,
                               bool *is_code, bool *is_sub,
                               bool *is_jump, bool *is_data_ref)
{
    uint16_t stack[CHIP8_MEMORY_SIZE];
    size_t top = 0;

    push_addr(CHIP8_ROM_START_ADDR, end_addr, is_code, stack, &top);
    while (top > 0) {
        uint16_t pc = stack[--top];
        uint16_t opcode = (mem[pc] << 8) | mem[pc + 1];
        uint8_t  N   = opcode & 0x000F;
        uint8_t  NN  = opcode & 0x00FF;
        uint16_t NNN = opcode & 0x0FFF;

        switch (opcode & 0xF000) {
            case 0x0000:
                if (opcode != 0x00EE)
                    push_addr(pc + 2, end_addr, is_code, stack, &top);
                break;
            case 0x1000:
                mark_if_in_rom(NNN, end_addr, is_jump);
                push_addr(NNN, end_addr, is_code, stack, &top);
                break;
            case 0x2000:
                mark_if_in_rom(NNN, end_addr, is_sub);
                push_addr(NNN, end_addr, is_code, stack, &top);
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                break;
            case 0x3000:
            case 0x4000:
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                push_addr(pc + 4, end_addr, is_code, stack, &top);
                break;
            case 0x5000:
            case 0x9000:
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                if (N == 0x0)
                    push_addr(pc + 4, end_addr, is_code, stack, &top);
                break;
            case 0xA000:
                mark_if_in_rom(NNN, end_addr, is_data_ref);
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                break;
            case 0xB000:
                mark_if_in_rom(NNN, end_addr, is_jump);
                push_addr(NNN, end_addr, is_code, stack, &top);
                break;
            case 0xE000:
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                if (NN == 0x9E || NN == 0xA1)
                    push_addr(pc + 4, end_addr, is_code, stack, &top);
                break;
            default:
                push_addr(pc + 2, end_addr, is_code, stack, &top);
                break;
        }
    }
}

bool chip8_decompile(const char *filename)
{
    if (filename == NULL)
        return false;

    FILE *f = fopen(filename, "rb");
    if (f == NULL) {
        fprintf(stderr, "Erreur: impossible d'ouvrir %s\n", filename);
        return false;
    }

    uint8_t mem[CHIP8_MEMORY_SIZE + 1] = {0};
    const size_t max_rom_size = CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR;
    size_t rom_size = fread(&mem[CHIP8_ROM_START_ADDR], 1, max_rom_size + 1, f);
    bool read_err = ferror(f) != 0;
    fclose(f);

    if (read_err) {
        fprintf(stderr, "Erreur: impossible de lire %s\n", filename);
        return false;
    }
    if (rom_size > max_rom_size) {
        fprintf(stderr, "Erreur: ROM trop grande (%s)\n", filename);
        return false;
    }

    uint16_t end_addr = (uint16_t)(CHIP8_ROM_START_ADDR + rom_size);
    bool is_code[CHIP8_MEMORY_SIZE] = {false};
    bool is_sub[CHIP8_MEMORY_SIZE] = {false};
    bool is_jump[CHIP8_MEMORY_SIZE] = {false};
    bool is_data_ref[CHIP8_MEMORY_SIZE] = {false};

    trace_control_flow(mem, end_addr, is_code, is_sub, is_jump, is_data_ref);

    bool in_data = false;
    for (uint16_t addr = CHIP8_ROM_START_ADDR; addr < end_addr;) {
        if (is_code[addr]) {
            if (is_sub[addr]) {
                printf("%ssub_%03X:\n", addr == CHIP8_ROM_START_ADDR ? "" : "\n", addr);
            } else {
                if (in_data)
                    printf("\n");
                if (is_jump[addr])
                    printf("loc_%03X:\n", addr);
            }
            in_data = false;
            uint16_t opcode = (mem[addr] << 8) | mem[addr + 1];
            printf("0x%03X: %04X -> ", addr, opcode);
            print_opcode(opcode);
            addr += 2;
        } else {
            if (!in_data || is_data_ref[addr])
                printf("\n; --- DATA 0x%03X ---\n", addr);
            in_data = true;
            print_data_byte(addr, mem[addr]);
            addr += 1;
        }
    }
    return true;
}
