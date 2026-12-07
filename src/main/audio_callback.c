#include "chip8.h"

void audio_callback(void *userdata, Uint8 *stream, int len)
{
    SDL_atomic_t *sound_active = (SDL_atomic_t *)userdata;
    int16_t *samples = (int16_t *)stream;
    int sample_count = len / (int)sizeof(int16_t);
    static uint32_t sample_index = 0;
    const int half_period = CHIP8_AUDIO_FREQ / (CHIP8_AUDIO_TONE_HZ * 2);
    const int16_t amplitude = CHIP8_AUDIO_AMPLITUDE;

    if (SDL_AtomicGet(sound_active) == 0) {
        memset(stream, 0, len);
        sample_index = 0;
        return;
    }

    for (int i = 0; i < sample_count; i++) {
        samples[i] = ((sample_index / half_period) % 2) ? amplitude : -amplitude;
        sample_index++;
    }
}
