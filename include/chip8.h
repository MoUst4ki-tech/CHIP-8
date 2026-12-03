#ifndef CHIP8_H
#define CHIP8_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define EXIT_VALUE 84

typedef struct {
    uint8_t  memory[4096];
    uint8_t  V[16];
    uint16_t I;
    uint16_t pc;
    uint16_t stack[16];
    uint8_t  sp;
    uint8_t  delay_timer;
    uint8_t  sound_timer;
    uint8_t  display[64 * 32];
    uint8_t  keypad[16];
    int8_t   waiting_key;
    bool     draw_flag;
} Chip8;

void chip8_init(Chip8 *chip8);
bool chip8_load_rom(Chip8 *chip8, const char *filename);
void chip8_cycle(Chip8 *chip8);

#endif