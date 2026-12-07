#include "chip8.h"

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
