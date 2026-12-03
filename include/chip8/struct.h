#ifndef CHIP8_STRUCT_H
#define CHIP8_STRUCT_H

#include "include.h"
#include "define.h"

typedef struct {
    uint8_t  memory[CHIP8_MEMORY_SIZE];
    uint8_t  V[CHIP8_REG_COUNT];
    uint16_t I;
    uint16_t pc;
    uint16_t stack[CHIP8_STACK_SIZE];
    uint8_t  sp;
    uint8_t  delay_timer;
    uint8_t  sound_timer;
    uint8_t  display[CHIP8_DISPLAY_WIDTH * CHIP8_DISPLAY_HEIGHT];
    uint8_t  keypad[CHIP8_KEY_COUNT];
    int8_t   waiting_key;
    bool     draw_flag;
} Chip8;

#endif
