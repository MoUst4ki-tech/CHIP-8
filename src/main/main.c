#include "chip8.h"

int main(int argc, char **argv)
{
    srand(time(NULL));
    if (argc == 2 && strcmp(argv[1], "--gui") == 0)
        return chip8_run_gui(NULL);
    if (argc == 3 && strcmp(argv[1], "--gui") == 0)
        return chip8_run_gui(argv[2]);
    if (argc == 3 && strcmp(argv[1], "-d") == 0)
        return chip8_decompile(argv[2]) ? 0 : EXIT_VALUE;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s [--gui [rom.ch8] | -d <rom.ch8> | <rom.ch8>]\n", argv[0]);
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