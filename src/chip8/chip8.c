#include "chip8.h"

static const uint8_t fontset[CHIP8_FONTSET_SIZE] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

void chip8_init(Chip8 *chip8)
{
    if (chip8 == NULL)
        return;
    memset(chip8, 0, sizeof(Chip8));
    chip8->pc = CHIP8_ROM_START_ADDR;
    chip8->waiting_key = -1;
    memcpy(&chip8->memory[CHIP8_FONTSET_ADDR], fontset, sizeof(fontset));
}

bool chip8_load_rom(Chip8 *chip8, const char *filename)
{
    if (chip8 == NULL || filename == NULL)
        return false;

    FILE *f = fopen(filename, "rb");
    if (f == NULL)
        return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    if (size <= 0 || size > (CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR)) {
        fclose(f);
        return false;
    }

    if (fread(&chip8->memory[CHIP8_ROM_START_ADDR], 1, (size_t)size, f) != (size_t)size) {
        fclose(f);
        return false;
    }
    fclose(f);
    return true;
}

void chip8_cycle(Chip8 *chip8)
{
    if (chip8 == NULL || chip8->pc + 1 >= CHIP8_MEMORY_SIZE)
        return;

    uint16_t opcode = (chip8->memory[chip8->pc] << 8) | chip8->memory[chip8->pc + 1];
    chip8->pc += 2;

    uint8_t  X   = (opcode & 0x0F00) >> 8;
    uint8_t  Y   = (opcode & 0x00F0) >> 4;
    uint8_t  N   = opcode & 0x000F;
    uint8_t  NN  = opcode & 0x00FF;
    uint16_t NNN = opcode & 0x0FFF;

    switch (opcode & 0xF000) {
        case 0x0000:
            switch (opcode) {
                case 0x00E0:
                    memset(chip8->display, 0, sizeof(chip8->display));
                    break;
                case 0x00EE:
                    if (chip8->sp > 0) {
                        chip8->sp--;
                        chip8->pc = chip8->stack[chip8->sp];
                    }
                    break;
                default:
                    printf("Opcode 0x0000 inconnu : 0x%04X\n", opcode);
                    break;
            }
            break;

        case 0x1000:
            chip8->pc = NNN;
            break;

        case 0x6000:
            chip8->V[X] = NN;
            break;

        case 0x7000:
            chip8->V[X] += NN;
            break;

        case 0xA000:
            chip8->I = NNN;
            break;
        case 0xD000: {
            uint8_t x = chip8->V[X] % CHIP8_DISPLAY_WIDTH;
            uint8_t y = chip8->V[Y] % CHIP8_DISPLAY_HEIGHT;
            chip8->V[0xF] = 0;

            for (uint8_t row = 0; row < N; row++) {
                uint8_t sprite_byte = chip8->memory[chip8->I + row];
                uint8_t py = y + row;
                if (py >= CHIP8_DISPLAY_HEIGHT)
                    break;

                for (uint8_t col = 0; col < 8; col++) {
                    uint8_t px = x + col;
                    if (px >= CHIP8_DISPLAY_WIDTH)
                        break;

                    if (sprite_byte & (0x80 >> col)) {
                        uint16_t idx = py * CHIP8_DISPLAY_WIDTH + px;
                        if (chip8->display[idx] == 1)
                            chip8->V[0xF] = 1;
                        chip8->display[idx] ^= 1;
                    }
                }
            }
            chip8->draw_flag = true;
            break;
        }
        case 0x2000:
            if (chip8->sp < CHIP8_STACK_SIZE) {
                chip8->stack[chip8->sp] = chip8->pc;
                chip8->sp++;
                chip8->pc = NNN;
            }
            break;
        case 0x3000:
            if (chip8->V[X] == NN)
                chip8->pc += 2;
            break;
        case 0x4000:
            if (chip8->V[X] != NN)
                chip8->pc += 2;
            break;
        case 0x5000:
            if (chip8->V[X] == chip8->V[Y])
                chip8->pc += 2;
            break;
        case 0x9000:
            if (chip8->V[X] != chip8->V[Y])
                chip8->pc += 2;
            break;
        case 0xB000:
            chip8->pc = NNN + chip8->V[0];
            break;
        case 0x8000:
            switch (N) {
                case 0x0:
                    chip8->V[X] = chip8->V[Y];
                    break;
                case 0x1:
                    chip8->V[X] = chip8->V[Y] | chip8->V[X];
                    chip8->V[0xF] = 0;
                    break;
                case 0x2:
                    chip8->V[X] = chip8->V[Y] & chip8->V[X];
                    chip8->V[0xF] = 0;
                    break;
                case 0x3:
                    chip8->V[X] = chip8->V[Y] ^ chip8->V[X];
                    chip8->V[0xF] = 0;
                    break;
                case 0x4:
                    uint16_t VAR_COMPUTE;
                    VAR_COMPUTE = chip8->V[Y] + chip8->V[X];
                    chip8->V[X] = VAR_COMPUTE & 0xFF;
                    if (VAR_COMPUTE > 255) {
                        chip8->V[0xF] = 1;
                    } else {
                        chip8->V[0xF] = 0;
                    }
                    break;
                case 0x5:
                    int FLAG;
                    if (chip8->V[X] >= chip8->V[Y]) {
                        FLAG = 1;
                    } else {
                        FLAG = 0;
                    }
                    chip8->V[X] = chip8->V[X] - chip8->V[Y];
                    chip8->V[0xF] = FLAG;
                    break;
                case 0x7:
                    int FLAG_SIMPLE;
                    if (chip8->V[Y] >= chip8->V[X]) {
                        FLAG_SIMPLE = 1;
                    } else {
                        FLAG_SIMPLE = 0;
                    }
                    chip8->V[X] = chip8->V[Y] - chip8->V[X];
                    chip8->V[0xF] = FLAG_SIMPLE;
                    break;
                case 0x6:
                    int SAVE_LESS_BIT;
                    SAVE_LESS_BIT = chip8->V[Y] & 0x01;
                    chip8->V[X] = chip8->V[Y] >> 1;
                    chip8->V[0xF] = SAVE_LESS_BIT;
                    break;
                case 0xE:
                    int SAVE_STRONG_BIT;
                    SAVE_STRONG_BIT = (chip8->V[Y] & 0x80) >> 7;
                    chip8->V[X] = chip8->V[Y] << 1;
                    chip8->V[0xF] = SAVE_STRONG_BIT;
                    break;
                default:
                    printf("Opcode 8xxx inconnu : 0x%04X\n", opcode);
                    break;
            }
            break;
        case 0xC000:
            chip8->V[X] = (rand() % 256) & NN;
            break;
        case 0xF000:
            switch (NN) {
                case 0x1E:
                    chip8->I += chip8->V[X];
                    break;
                case 0x29:
                    int CHAR;
                    CHAR = chip8->V[X] & 0x0F;
                    CHAR = CHAR * 5 + CHIP8_FONTSET_ADDR;
                    chip8->I = CHAR;
                    break;
                case 0x33:
                    chip8->memory[chip8->I] = chip8->V[X] / 100;
                    chip8->memory[chip8->I + 1] = (chip8->V[X] / 10) % 10;
                    chip8->memory[chip8->I+ 2] = chip8->V[X] % 10;
                    break;
                case 0x55:
                    int i = 0;
                    while (i <= X){
                        chip8->memory[chip8->I + i] = chip8->V[i];
                        i++;
                    }
                    chip8->I += X + 1;
                    break;
                case 0x65:
                    int n = 0;
                    while (n <= X){
                        chip8->V[n] = chip8->memory[chip8->I + n];
                        n++;
                    }
                    chip8->I += X + 1;
                    break;
                case 0x07:
                    chip8->V[X] = chip8->delay_timer;
                    break;
                case 0x15:
                    chip8->delay_timer = chip8->V[X];
                    break;
                case 0x18:
                    chip8->sound_timer = chip8->V[X];
                    break;
                case 0x0A: {
                    if (chip8->waiting_key == -1) {
                        for (int k = 0; k <= 15; k++) {
                            if (chip8->keypad[k] != 0) {
                                chip8->waiting_key = k;
                                break;
                            }
                        }
                        chip8->pc -= 2;
                    } else if (chip8->keypad[chip8->waiting_key] == 0) {
                        chip8->V[X] = (uint8_t)chip8->waiting_key;
                        chip8->waiting_key = -1;
                    } else {
                        chip8->pc -= 2;
                    }
                    break;
                }
                default:
                    printf("Opcode Fxxx inconnu : 0x%04X\n", opcode);
                    break;
            }
            break;
            case 0xE000: {
                switch (NN) {
                    case 0x9E:
                        if (chip8->keypad[chip8->V[X] & 0x0F] != 0)
                            chip8->pc += 2;
                        break;
                    case 0xA1:
                        if (chip8->keypad[chip8->V[X] & 0x0F] == 0)
                        chip8->pc += 2;
                        break;
                    default:
                        printf("Opcode Exxx inconnu : 0x%04X\n", opcode);
                        break;
                }
            }
            break;
        default:
            printf("Opcode inconnu : 0x%04X\n", opcode);
            break;
    }
}