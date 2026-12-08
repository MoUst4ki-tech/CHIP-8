#include "gui.h"

static const GuiTheme GUI_THEMES[GUI_THEME_COUNT] = {
    {
        .name      = "Classic",
        .bg        = { 15,  17,  23, 255},
        .panel     = { 24,  28,  38, 255},
        .panel_alt = { 34,  40,  54, 255},
        .border    = { 58,  68,  90, 255},
        .text      = {230, 235, 245, 255},
        .text_dim  = {138, 148, 170, 255},
        .accent    = { 86, 165, 255, 255},
        .pixel_on  = {245, 248, 255, 255},
        .pixel_off = { 10,  12,  16, 255},
        .danger    = {235,  90,  90, 255},
        .success   = { 76, 209, 130, 255}
    },
    {
        .name      = "Amber",
        .bg        = { 20,  14,   8, 255},
        .panel     = { 32,  22,  12, 255},
        .panel_alt = { 48,  34,  18, 255},
        .border    = { 96,  66,  30, 255},
        .text      = {255, 210, 128, 255},
        .text_dim  = {175, 130,  72, 255},
        .accent    = {255, 168,  38, 255},
        .pixel_on  = {255, 184,  48, 255},
        .pixel_off = { 18,  10,   4, 255},
        .danger    = {240,  95,  70, 255},
        .success   = {160, 215,  90, 255}
    },
    {
        .name      = "Matrix",
        .bg        = {  8,  16,  10, 255},
        .panel     = { 14,  28,  18, 255},
        .panel_alt = { 22,  42,  28, 255},
        .border    = { 40,  92,  54, 255},
        .text      = {160, 255, 180, 255},
        .text_dim  = { 86, 155, 102, 255},
        .accent    = { 50, 235, 110, 255},
        .pixel_on  = { 68, 255, 120, 255},
        .pixel_off = {  4,  12,   6, 255},
        .danger    = {235,  95,  95, 255},
        .success   = { 80, 255, 140, 255}
    },
    {
        .name      = "GameBoy",
        .bg        = { 18,  30,  22, 255},
        .panel     = { 28,  46,  34, 255},
        .panel_alt = { 44,  68,  50, 255},
        .border    = { 88, 120,  86, 255},
        .text      = {210, 232, 168, 255},
        .text_dim  = {138, 166, 112, 255},
        .accent    = {155, 188,  15, 255},
        .pixel_on  = { 15,  56,  15, 255},
        .pixel_off = {155, 188,  15, 255},
        .danger    = {220, 100,  80, 255},
        .success   = {140, 200,  70, 255}
    },
    {
        .name      = "Cyber",
        .bg        = { 12,  10,  26, 255},
        .panel     = { 22,  18,  44, 255},
        .panel_alt = { 34,  28,  66, 255},
        .border    = { 88,  58, 148, 255},
        .text      = {230, 240, 255, 255},
        .text_dim  = {145, 140, 190, 255},
        .accent    = { 42, 226, 255, 255},
        .pixel_on  = { 54, 238, 255, 255},
        .pixel_off = { 14,   8,  30, 255},
        .danger    = {255,  72, 148, 255},
        .success   = { 72, 240, 188, 255}
    }
};

static const int KEYPAD_LAYOUT[4][4] = {
    {0x1, 0x2, 0x3, 0xC},
    {0x4, 0x5, 0x6, 0xD},
    {0x7, 0x8, 0x9, 0xE},
    {0xA, 0x0, 0xB, 0xF}
};

const GuiTheme *gui_get_theme(int index)
{
    int idx = index % GUI_THEME_COUNT;

    if (idx < 0)
        idx += GUI_THEME_COUNT;
    return &GUI_THEMES[idx];
}

void gui_state_init(GuiState *state, const char *roms_dir)
{
    if (state == NULL)
        return;

    memset(state, 0, sizeof(*state));
    chip8_init(&state->chip8);
    gui_scan_roms(&state->roms, roms_dir);
    state->selected_rom = -1;
    state->paused = true;
    state->running = true;
    state->cycles_per_frame = CHIP8_CYCLES_PER_FRAME;
    state->hover_btn = GUI_BTN_NONE;
    state->hover_rom = -1;
    state->mouse_key = -1;
    snprintf(state->status_msg, sizeof(state->status_msg),
             "Select a ROM from the list");
}

static const char *basename_of(const char *path)
{
    const char *slash = strrchr(path, '/');

    return slash ? slash + 1 : path;
}

bool gui_state_load_rom(GuiState *state, const char *path)
{
    if (state == NULL || path == NULL)
        return false;

    Chip8 next;
    chip8_init(&next);
    if (!chip8_load_rom(&next, path)) {
        snprintf(state->status_msg, sizeof(state->status_msg),
                 "Failed to load %s", basename_of(path));
        return false;
    }

    state->chip8 = next;
    state->rom_loaded = true;
    state->paused = false;
    state->mouse_key = -1;
    snprintf(state->loaded_path, sizeof(state->loaded_path), "%s", path);
    snprintf(state->loaded_name, sizeof(state->loaded_name), "%s", basename_of(path));
    snprintf(state->status_msg, sizeof(state->status_msg),
             "Loaded %s", state->loaded_name);

    state->selected_rom = -1;
    for (int i = 0; i < state->roms.count; i++) {
        if (strcmp(state->roms.entries[i].path, path) == 0) {
            state->selected_rom = i;
            break;
        }
    }
    return true;
}

bool gui_state_select_rom(GuiState *state, int index)
{
    if (state == NULL || index < 0 || index >= state->roms.count)
        return false;
    return gui_state_load_rom(state, state->roms.entries[index].path);
}

void gui_state_reset(GuiState *state)
{
    if (state == NULL || !state->rom_loaded)
        return;

    char path_copy[GUI_PATH_MAX];
    snprintf(path_copy, sizeof(path_copy), "%s", state->loaded_path);
    gui_state_load_rom(state, path_copy);
    snprintf(state->status_msg, sizeof(state->status_msg),
             "Reset %s", state->loaded_name);
}

void gui_state_step(GuiState *state)
{
    if (state == NULL || !state->rom_loaded)
        return;

    state->paused = true;
    chip8_cycle(&state->chip8);
    if (state->chip8.delay_timer > 0)
        state->chip8.delay_timer--;
    if (state->chip8.sound_timer > 0)
        state->chip8.sound_timer--;
    snprintf(state->status_msg, sizeof(state->status_msg),
             "Stepped -> PC=0x%03X", state->chip8.pc);
}

void gui_state_toggle_pause(GuiState *state)
{
    if (state == NULL || !state->rom_loaded)
        return;
    state->paused = !state->paused;
    snprintf(state->status_msg, sizeof(state->status_msg),
             state->paused ? "Paused" : "Running");
}

void gui_state_toggle_mute(GuiState *state)
{
    if (state == NULL)
        return;
    state->muted = !state->muted;
    snprintf(state->status_msg, sizeof(state->status_msg),
             state->muted ? "Sound muted" : "Sound enabled");
}

void gui_state_adjust_speed(GuiState *state, int delta)
{
    if (state == NULL)
        return;
    int next = state->cycles_per_frame + delta;
    if (next < GUI_MIN_SPEED)
        next = GUI_MIN_SPEED;
    if (next > GUI_MAX_SPEED)
        next = GUI_MAX_SPEED;
    state->cycles_per_frame = next;
}

void gui_state_next_theme(GuiState *state)
{
    if (state == NULL)
        return;
    state->theme_idx = (state->theme_idx + 1) % GUI_THEME_COUNT;
    snprintf(state->status_msg, sizeof(state->status_msg),
             "Theme: %s", gui_get_theme(state->theme_idx)->name);
}

void gui_state_scroll(GuiState *state, int delta)
{
    if (state == NULL)
        return;
    int max_scroll = state->roms.count - GUI_ROM_VISIBLE_ROWS;
    if (max_scroll < 0)
        max_scroll = 0;
    state->scroll_offset += delta;
    if (state->scroll_offset < 0)
        state->scroll_offset = 0;
    if (state->scroll_offset > max_scroll)
        state->scroll_offset = max_scroll;
}

SDL_Rect gui_button_rect(GuiButtonId id)
{
    static const SDL_Rect rects[GUI_BTN_COUNT] = {
        {260, GUI_TOOLBAR_Y,  96, GUI_TOOLBAR_H}, // PLAY / PAUSE
        {364, GUI_TOOLBAR_Y,  68, GUI_TOOLBAR_H}, // STEP
        {440, GUI_TOOLBAR_Y,  74, GUI_TOOLBAR_H}, // RESET
        {524, GUI_TOOLBAR_Y,  32, GUI_TOOLBAR_H}, // SPEED -
        {616, GUI_TOOLBAR_Y,  32, GUI_TOOLBAR_H}, // SPEED +
        {658, GUI_TOOLBAR_Y,  96, GUI_TOOLBAR_H}, // MUTE
        {762, GUI_TOOLBAR_Y, 138, GUI_TOOLBAR_H}  // THEME
    };

    if (id < 0 || id >= GUI_BTN_COUNT)
        return (SDL_Rect){0, 0, 0, 0};
    return rects[id];
}

SDL_Rect gui_keypad_rect(int row, int col)
{
    return (SDL_Rect){
        GUI_KEYPAD_X + col * (GUI_KEYPAD_CELL_W + GUI_KEYPAD_GAP),
        GUI_KEYPAD_Y + row * (GUI_KEYPAD_CELL_H + GUI_KEYPAD_GAP),
        GUI_KEYPAD_CELL_W,
        GUI_KEYPAD_CELL_H
    };
}

int gui_keypad_value(int row, int col)
{
    if (row < 0 || row >= 4 || col < 0 || col >= 4)
        return -1;
    return KEYPAD_LAYOUT[row][col];
}
