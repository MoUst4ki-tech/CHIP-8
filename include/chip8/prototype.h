#ifndef CHIP8_PROTOTYPE_H
#define CHIP8_PROTOTYPE_H

#include "struct.h"

void chip8_init(Chip8 *chip8);
bool chip8_load_rom(Chip8 *chip8, const char *filename);
void chip8_cycle(Chip8 *chip8);

void audio_callback(void *userdata, Uint8 *stream, int len);
int map_key(SDL_Scancode scancode);
void chip8_format_opcode(uint16_t opcode, char *buf, size_t size);
bool chip8_decompile(const char *filename);
int chip8_run_gui(const char *initial_rom);

#endif
