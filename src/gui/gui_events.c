#include "gui.h"

static bool point_in_rect(int x, int y, SDL_Rect r)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

static int hit_test_button(int x, int y)
{
    for (int i = 0; i < GUI_BTN_COUNT; i++) {
        if (point_in_rect(x, y, gui_button_rect((GuiButtonId)i)))
            return i;
    }
    return GUI_BTN_NONE;
}

static int hit_test_rom(const GuiState *st, int x, int y)
{
    SDL_Rect area = {GUI_ROM_LIST_X, GUI_ROM_LIST_Y,
                     GUI_ROM_LIST_W, GUI_ROM_VISIBLE_ROWS * GUI_ROM_ROW_H};

    if (!point_in_rect(x, y, area))
        return -1;
    int row = (y - GUI_ROM_LIST_Y) / GUI_ROM_ROW_H;
    int idx = st->scroll_offset + row;
    return (idx >= 0 && idx < st->roms.count) ? idx : -1;
}

static int hit_test_keypad(int x, int y)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (point_in_rect(x, y, gui_keypad_rect(row, col)))
                return gui_keypad_value(row, col);
        }
    }
    return -1;
}

static void handle_button_click(GuiState *st, int btn)
{
    switch (btn) {
        case GUI_BTN_PLAY_PAUSE: gui_state_toggle_pause(st); break;
        case GUI_BTN_STEP:       gui_state_step(st); break;
        case GUI_BTN_RESET:      gui_state_reset(st); break;
        case GUI_BTN_SPEED_DOWN: gui_state_adjust_speed(st, -2); break;
        case GUI_BTN_SPEED_UP:   gui_state_adjust_speed(st, 2); break;
        case GUI_BTN_MUTE:       gui_state_toggle_mute(st); break;
        case GUI_BTN_THEME:      gui_state_next_theme(st); break;
        default:                 break;
    }
}

static void handle_keydown(GuiState *st, const SDL_KeyboardEvent *key)
{
    switch (key->keysym.sym) {
        case SDLK_ESCAPE:    st->running = false; return;
        case SDLK_SPACE:     gui_state_toggle_pause(st); return;
        case SDLK_n:
        case SDLK_F5:        gui_state_step(st); return;
        case SDLK_BACKSPACE:
        case SDLK_F2:        gui_state_reset(st); return;
        case SDLK_t:         gui_state_next_theme(st); return;
        case SDLK_m:         gui_state_toggle_mute(st); return;
        case SDLK_EQUALS:
        case SDLK_KP_PLUS:
        case SDLK_UP:        gui_state_adjust_speed(st, 2); return;
        case SDLK_MINUS:
        case SDLK_KP_MINUS:
        case SDLK_DOWN:      gui_state_adjust_speed(st, -2); return;
        default:             break;
    }

    int k = map_key(key->keysym.scancode);
    if (k != -1)
        st->chip8.keypad[k] = 1;
}

void gui_handle_event(GuiState *state, const SDL_Event *ev)
{
    if (state == NULL || ev == NULL)
        return;

    switch (ev->type) {
        case SDL_QUIT:
            state->running = false;
            break;
        case SDL_KEYDOWN:
            handle_keydown(state, &ev->key);
            break;
        case SDL_KEYUP: {
            int k = map_key(ev->key.keysym.scancode);
            if (k != -1)
                state->chip8.keypad[k] = 0;
            break;
        }
        case SDL_MOUSEMOTION:
            state->hover_btn = hit_test_button(ev->motion.x, ev->motion.y);
            state->hover_rom = hit_test_rom(state, ev->motion.x, ev->motion.y);
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (ev->button.button == SDL_BUTTON_LEFT) {
                int x = ev->button.x;
                int y = ev->button.y;
                int btn = hit_test_button(x, y);
                if (btn != GUI_BTN_NONE) {
                    handle_button_click(state, btn);
                    break;
                }
                int rom_idx = hit_test_rom(state, x, y);
                if (rom_idx != -1) {
                    gui_state_select_rom(state, rom_idx);
                    break;
                }
                int key_val = hit_test_keypad(x, y);
                if (key_val != -1) {
                    state->mouse_key = key_val;
                    state->chip8.keypad[key_val] = 1;
                }
            }
            break;
        case SDL_MOUSEBUTTONUP:
            if (ev->button.button == SDL_BUTTON_LEFT && state->mouse_key != -1) {
                state->chip8.keypad[state->mouse_key] = 0;
                state->mouse_key = -1;
            }
            break;
        case SDL_MOUSEWHEEL:
            gui_state_scroll(state, -ev->wheel.y);
            break;
        default:
            break;
    }
}
