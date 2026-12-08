#include "gui.h"

int chip8_run_gui(const char *initial_rom)
{
    GuiState state;

    gui_state_init(&state, "roms");
    if (initial_rom != NULL && !gui_state_load_rom(&state, initial_rom)) {
        fprintf(stderr, "Erreur: impossible de charger %s\n", initial_rom);
        return EXIT_VALUE;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0)
        return EXIT_VALUE;

    SDL_Window *window = SDL_CreateWindow(
        "CHIP-8 Studio",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        GUI_WINDOW_WIDTH, GUI_WINDOW_HEIGHT, 0
    );
    if (window == NULL) {
        SDL_Quit();
        return EXIT_VALUE;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer == NULL) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_VALUE;
    }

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

    SDL_Event event;
    while (state.running) {
        while (SDL_PollEvent(&event))
            gui_handle_event(&state, &event);

        if (state.rom_loaded && !state.paused) {
            for (int i = 0; i < state.cycles_per_frame; i++) {
                chip8_cycle(&state.chip8);
                if (state.chip8.draw_flag) {
                    state.chip8.draw_flag = false;
                    break;
                }
            }
            if (state.chip8.delay_timer > 0)
                state.chip8.delay_timer--;
            if (state.chip8.sound_timer > 0)
                state.chip8.sound_timer--;
        }

        int beep = (!state.muted && state.rom_loaded && !state.paused
                    && state.chip8.sound_timer > 0) ? 1 : 0;
        SDL_AtomicSet(&sound_active, beep);

        gui_render(renderer, &state);
        SDL_Delay(CHIP8_FRAME_DELAY_MS);
    }

    if (audio_dev != 0)
        SDL_CloseAudioDevice(audio_dev);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
