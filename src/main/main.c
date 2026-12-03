#include "chip8.h"

static void audio_callback(void *userdata, Uint8 *stream, int len)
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

static int map_key(SDL_Scancode scancode)
{
    switch (scancode) {
        case SDL_SCANCODE_X: return 0x0;
        case SDL_SCANCODE_1: return 0x1;
        case SDL_SCANCODE_2: return 0x2;
        case SDL_SCANCODE_3: return 0x3;
        case SDL_SCANCODE_Q: return 0x4;
        case SDL_SCANCODE_W: return 0x5;
        case SDL_SCANCODE_E: return 0x6;
        case SDL_SCANCODE_A: return 0x7;
        case SDL_SCANCODE_S: return 0x8;
        case SDL_SCANCODE_D: return 0x9;
        case SDL_SCANCODE_Z: return 0xA;
        case SDL_SCANCODE_C: return 0xB;
        case SDL_SCANCODE_4: return 0xC;
        case SDL_SCANCODE_R: return 0xD;
        case SDL_SCANCODE_F: return 0xE;
        case SDL_SCANCODE_V: return 0xF;
        default:             return -1;
    }
}

int main(int argc, char **argv)
{
    srand(time(NULL));
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <rom.ch8>\n", argv[0]);
        return EXIT_VALUE;
    }

    Chip8 chip8;
    chip8_init(&chip8);
    if (!chip8_load_rom(&chip8, argv[1])) {
        fprintf(stderr, "Erreur: impossible de charger %s\n", argv[1]);
        return EXIT_VALUE;
    }

   if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0)
        return EXIT_VALUE;

    SDL_Window *window = SDL_CreateWindow(
        "CHIP-8",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        CHIP8_WINDOW_WIDTH, CHIP8_WINDOW_HEIGHT, 0
    );
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    SDL_atomic_t sound_active;
    SDL_AtomicSet(&sound_active, 0);

    SDL_AudioSpec want = {
        .freq = CHIP8_AUDIO_FREQ,
        .format = AUDIO_S16SYS,
        .channels = 1,
        .samples = CHIP8_AUDIO_SAMPLES,
        .callback = audio_callback,
        .userdata = &sound_active
    };
    SDL_AudioDeviceID audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio_dev != 0)
        SDL_PauseAudioDevice(audio_dev, 0);

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                running = false;
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE)
                    running = false;
                int k = map_key(event.key.keysym.scancode);
                if (k != -1)
                    chip8.keypad[k] = 1;
            }
            if (event.type == SDL_KEYUP) {
                int k = map_key(event.key.keysym.scancode);
                if (k != -1)
                    chip8.keypad[k] = 0;
            }
        }

        for (int i = 0; i < CHIP8_CYCLES_PER_FRAME; i++) {
            chip8_cycle(&chip8);
            if (chip8.draw_flag) {
                chip8.draw_flag = false;
                break;
            }
        }

        SDL_AtomicSet(&sound_active, chip8.sound_timer > 0 ? 1 : 0);

        if (chip8.delay_timer > 0)
            chip8.delay_timer--;
        if (chip8.sound_timer > 0)
            chip8.sound_timer--;

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int y = 0; y < CHIP8_DISPLAY_HEIGHT; y++) {
            for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) {
                if (chip8.display[y * CHIP8_DISPLAY_WIDTH + x]) {
                    SDL_Rect pixel = {
                        x * CHIP8_DISPLAY_SCALE,
                        y * CHIP8_DISPLAY_SCALE,
                        CHIP8_DISPLAY_SCALE,
                        CHIP8_DISPLAY_SCALE
                    };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(CHIP8_FRAME_DELAY_MS);
    }

    if (audio_dev != 0)
        SDL_CloseAudioDevice(audio_dev);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}