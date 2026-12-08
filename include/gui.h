#ifndef CHIP8_GUI_H
#define CHIP8_GUI_H

#include "chip8.h"

#define GUI_WINDOW_WIDTH        1280
#define GUI_WINDOW_HEIGHT       760
#define GUI_HEADER_HEIGHT       44
#define GUI_LEFT_WIDTH          240
#define GUI_RIGHT_X             920
#define GUI_RIGHT_WIDTH         360

#define GUI_SCREEN_X            260
#define GUI_SCREEN_Y            60
#define GUI_SCREEN_W            640
#define GUI_SCREEN_H            320

#define GUI_ROM_LIST_X          12
#define GUI_ROM_LIST_Y          76
#define GUI_ROM_LIST_W          216
#define GUI_ROM_ROW_H           28
#define GUI_ROM_VISIBLE_ROWS    15

#define GUI_KEYPAD_X            12
#define GUI_KEYPAD_Y            564
#define GUI_KEYPAD_CELL_W       50
#define GUI_KEYPAD_CELL_H       40
#define GUI_KEYPAD_GAP          5

#define GUI_TOOLBAR_Y           394
#define GUI_TOOLBAR_H           38

#define GUI_DISASM_X            260
#define GUI_DISASM_Y            446
#define GUI_DISASM_W            640
#define GUI_DISASM_H            300

#define GUI_MAX_ROMS            128
#define GUI_PATH_MAX            512
#define GUI_NAME_MAX            96
#define GUI_MIN_SPEED           1
#define GUI_MAX_SPEED           40
#define GUI_THEME_COUNT         5

typedef struct {
    const char *name;
    SDL_Color bg;
    SDL_Color panel;
    SDL_Color panel_alt;
    SDL_Color border;
    SDL_Color text;
    SDL_Color text_dim;
    SDL_Color accent;
    SDL_Color pixel_on;
    SDL_Color pixel_off;
    SDL_Color danger;
    SDL_Color success;
} GuiTheme;

typedef struct {
    char path[GUI_PATH_MAX];
    char label[GUI_NAME_MAX];
} GuiRomEntry;

typedef struct {
    GuiRomEntry entries[GUI_MAX_ROMS];
    int count;
} GuiRomList;

typedef enum {
    GUI_BTN_NONE = -1,
    GUI_BTN_PLAY_PAUSE = 0,
    GUI_BTN_STEP,
    GUI_BTN_RESET,
    GUI_BTN_SPEED_DOWN,
    GUI_BTN_SPEED_UP,
    GUI_BTN_MUTE,
    GUI_BTN_THEME,
    GUI_BTN_COUNT
} GuiButtonId;

typedef struct {
    Chip8 chip8;
    GuiRomList roms;
    int selected_rom;
    int scroll_offset;
    bool rom_loaded;
    bool paused;
    bool muted;
    bool running;
    int cycles_per_frame;
    int theme_idx;
    int hover_btn;
    int hover_rom;
    int mouse_key;
    char loaded_path[GUI_PATH_MAX];
    char loaded_name[GUI_NAME_MAX];
    char status_msg[128];
} GuiState;

// Pure state & ROM scanner (unit-tested)
void gui_scan_roms(GuiRomList *list, const char *root_dir);
const GuiTheme *gui_get_theme(int index);
void gui_state_init(GuiState *state, const char *roms_dir);
bool gui_state_load_rom(GuiState *state, const char *path);
bool gui_state_select_rom(GuiState *state, int index);
void gui_state_reset(GuiState *state);
void gui_state_step(GuiState *state);
void gui_state_toggle_pause(GuiState *state);
void gui_state_toggle_mute(GuiState *state);
void gui_state_adjust_speed(GuiState *state, int delta);
void gui_state_next_theme(GuiState *state);
void gui_state_scroll(GuiState *state, int delta);
SDL_Rect gui_button_rect(GuiButtonId id);
SDL_Rect gui_keypad_rect(int row, int col);
int gui_keypad_value(int row, int col);

// SDL2 rendering & events
void gui_draw_text(SDL_Renderer *r, int x, int y, const char *text,
                   int scale, SDL_Color color);
void gui_render(SDL_Renderer *r, const GuiState *state);
void gui_handle_event(GuiState *state, const SDL_Event *ev);

#endif
