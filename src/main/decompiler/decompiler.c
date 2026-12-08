#include "chip8.h"

static void print_opcode(uint16_t opcode)
{
    char text[64];

    chip8_format_opcode(opcode, text, sizeof(text));
    printf("%s\n", text);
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
