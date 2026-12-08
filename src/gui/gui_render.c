#include "gui.h"

static void set_color(SDL_Renderer *r, SDL_Color c)
{
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

static void draw_box(SDL_Renderer *r, SDL_Rect rect, SDL_Color fill, SDL_Color border)
{
    set_color(r, fill);
    SDL_RenderFillRect(r, &rect);
    set_color(r, border);
    SDL_RenderDrawRect(r, &rect);
}

static void draw_centered_text(SDL_Renderer *r, SDL_Rect rect, const char *text,
                               int scale, SDL_Color color)
{
    int tw = (int)strlen(text) * 8 * scale;
    int th = 8 * scale;
    int tx = rect.x + (rect.w - tw) / 2;
    int ty = rect.y + (rect.h - th) / 2;

    gui_draw_text(r, tx, ty, text, scale, color);
}

static void draw_header(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    SDL_Rect bar = {0, 0, GUI_WINDOW_WIDTH, GUI_HEADER_HEIGHT};
    draw_box(r, bar, t->panel, t->border);

    gui_draw_text(r, 16, 14, "CHIP-8 STUDIO", 2, t->accent);

    char title[256];
    if (st->rom_loaded)
        snprintf(title, sizeof(title), "ROM: %.40s  |  %.44s", st->loaded_name, st->status_msg);
    else
        snprintf(title, sizeof(title), "%.90s", st->status_msg);
    gui_draw_text(r, 260, 18, title, 1, t->text);

    // Status pill on the right
    const char *badge_txt = !st->rom_loaded ? "IDLE" : (st->paused ? "PAUSED" : "RUNNING");
    SDL_Color badge_col = !st->rom_loaded ? t->text_dim : (st->paused ? t->danger : t->success);
    SDL_Rect pill = {GUI_WINDOW_WIDTH - 240, 10, 92, 24};
    draw_box(r, pill, t->panel_alt, badge_col);
    draw_centered_text(r, pill, badge_txt, 1, badge_col);

    char hz[32];
    snprintf(hz, sizeof(hz), "%d Hz", st->cycles_per_frame * 60);
    SDL_Rect hz_pill = {GUI_WINDOW_WIDTH - 138, 10, 74, 24};
    draw_box(r, hz_pill, t->panel_alt, t->border);
    draw_centered_text(r, hz_pill, hz, 1, t->text);

    SDL_Rect snd = {GUI_WINDOW_WIDTH - 56, 10, 44, 24};
    SDL_Color snd_col = st->muted ? t->danger : t->accent;
    draw_box(r, snd, t->panel_alt, snd_col);
    draw_centered_text(r, snd, st->muted ? "OFF" : "SND", 1, snd_col);
}

static void draw_rom_browser(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    SDL_Rect panel = {0, GUI_HEADER_HEIGHT, GUI_LEFT_WIDTH,
                      GUI_WINDOW_HEIGHT - GUI_HEADER_HEIGHT};
    draw_box(r, panel, t->panel, t->border);

    char hdr[48];
    snprintf(hdr, sizeof(hdr), "ROMS (%d)", st->roms.count);
    gui_draw_text(r, 14, 56, hdr, 1, t->accent);

    SDL_Rect list_box = {GUI_ROM_LIST_X, GUI_ROM_LIST_Y,
                         GUI_ROM_LIST_W, GUI_ROM_VISIBLE_ROWS * GUI_ROM_ROW_H};
    draw_box(r, list_box, t->bg, t->border);

    if (st->roms.count == 0) {
        draw_centered_text(r, list_box, "No .ch8 in roms/", 1, t->text_dim);
    } else {
        for (int row = 0; row < GUI_ROM_VISIBLE_ROWS; row++) {
            int idx = st->scroll_offset + row;
            if (idx >= st->roms.count)
                break;
            SDL_Rect item = {
                GUI_ROM_LIST_X + 2,
                GUI_ROM_LIST_Y + row * GUI_ROM_ROW_H + 2,
                GUI_ROM_LIST_W - 4,
                GUI_ROM_ROW_H - 3
            };
            bool is_sel = (idx == st->selected_rom);
            bool is_hov = (idx == st->hover_rom);
            if (is_sel) {
                draw_box(r, item, t->panel_alt, t->accent);
                SDL_Rect bar = {item.x, item.y, 4, item.h};
                set_color(r, t->accent);
                SDL_RenderFillRect(r, &bar);
            } else if (is_hov) {
                draw_box(r, item, t->panel_alt, t->border);
            }

            char clipped[25];
            snprintf(clipped, sizeof(clipped), "%.24s", st->roms.entries[idx].label);
            gui_draw_text(r, item.x + 8, item.y + 8, clipped, 1,
                          is_sel ? t->accent : t->text);
        }
    }

    // Keypad section at bottom of left sidebar
    gui_draw_text(r, 14, 544, "KEYPAD (click or keys)", 1, t->accent);
    static const char *KEY_HINTS[4][4] = {
        {"1", "2", "3", "4"},
        {"Q", "W", "E", "R"},
        {"A", "S", "D", "F"},
        {"Z", "X", "C", "V"}
    };
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            int key_val = gui_keypad_value(row, col);
            bool pressed = st->chip8.keypad[key_val] != 0;
            SDL_Rect cell = gui_keypad_rect(row, col);
            draw_box(r, cell, pressed ? t->accent : t->panel_alt,
                     pressed ? t->text : t->border);

            char hex_lbl[4];
            snprintf(hex_lbl, sizeof(hex_lbl), "%X", key_val);
            gui_draw_text(r, cell.x + 8, cell.y + 7, hex_lbl, 2,
                          pressed ? t->bg : t->text);
            gui_draw_text(r, cell.x + 34, cell.y + 26, KEY_HINTS[row][col], 1,
                          pressed ? t->bg : t->text_dim);
        }
    }
}

static void draw_chip8_screen(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    SDL_Rect frame = {GUI_SCREEN_X - 2, GUI_SCREEN_Y - 2,
                      GUI_SCREEN_W + 4, GUI_SCREEN_H + 4};
    draw_box(r, frame, t->pixel_off, t->accent);

    if (!st->rom_loaded) {
        SDL_Rect area = {GUI_SCREEN_X, GUI_SCREEN_Y, GUI_SCREEN_W, GUI_SCREEN_H};
        SDL_Rect t1 = {area.x, area.y + 100, area.w, 24};
        SDL_Rect t2 = {area.x, area.y + 148, area.w, 16};
        SDL_Rect t3 = {area.x, area.y + 178, area.w, 16};
        draw_centered_text(r, t1, "CHIP-8 EMULATOR", 2, t->accent);
        draw_centered_text(r, t2, "Click a ROM on the left to start", 1, t->text);
        draw_centered_text(r, t3, "SPACE: Pause  |  N: Step  |  T: Theme", 1, t->text_dim);
        return;
    }

    set_color(r, t->pixel_on);
    for (int y = 0; y < CHIP8_DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < CHIP8_DISPLAY_WIDTH; x++) {
            if (st->chip8.display[y * CHIP8_DISPLAY_WIDTH + x]) {
                SDL_Rect px = {
                    GUI_SCREEN_X + x * CHIP8_DISPLAY_SCALE,
                    GUI_SCREEN_Y + y * CHIP8_DISPLAY_SCALE,
                    CHIP8_DISPLAY_SCALE,
                    CHIP8_DISPLAY_SCALE
                };
                SDL_RenderFillRect(r, &px);
            }
        }
    }
}

static void draw_toolbar(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    char theme_lbl[32];
    snprintf(theme_lbl, sizeof(theme_lbl), "THEME:%s", t->name);

    const char *labels[GUI_BTN_COUNT] = {
        st->paused ? "PLAY" : "PAUSE",
        "STEP",
        "RESET",
        "-",
        "+",
        st->muted ? "UNMUTE" : "MUTE",
        theme_lbl
    };

    for (int i = 0; i < GUI_BTN_COUNT; i++) {
        SDL_Rect rect = gui_button_rect((GuiButtonId)i);
        bool hovered = (st->hover_btn == i);
        bool disabled = (!st->rom_loaded && i <= GUI_BTN_RESET);
        SDL_Color fill = hovered && !disabled ? t->panel_alt : t->panel;
        SDL_Color border = hovered && !disabled ? t->accent : t->border;
        SDL_Color txt = disabled ? t->text_dim : (hovered ? t->accent : t->text);

        if (i == GUI_BTN_PLAY_PAUSE && st->rom_loaded && !st->paused)
            border = t->success;
        draw_box(r, rect, fill, border);
        draw_centered_text(r, rect, labels[i], 1, txt);
    }

    // Speed readout between - and +
    SDL_Rect spd = {560, GUI_TOOLBAR_Y, 52, GUI_TOOLBAR_H};
    draw_box(r, spd, t->bg, t->border);
    char spd_txt[16];
    snprintf(spd_txt, sizeof(spd_txt), "%dx", st->cycles_per_frame);
    draw_centered_text(r, spd, spd_txt, 1, t->accent);
}

static void draw_disassembler(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    SDL_Rect box = {GUI_DISASM_X, GUI_DISASM_Y, GUI_DISASM_W, GUI_DISASM_H};
    draw_box(r, box, t->panel, t->border);

    char hdr[64];
    snprintf(hdr, sizeof(hdr), "LIVE DISASSEMBLER  (PC = 0x%03X)", st->chip8.pc);
    gui_draw_text(r, box.x + 12, box.y + 10, hdr, 1, t->accent);

    SDL_Rect line_sep = {box.x + 1, box.y + 26, box.w - 2, 1};
    set_color(r, t->border);
    SDL_RenderFillRect(r, &line_sep);

    if (!st->rom_loaded) {
        draw_centered_text(r, box, "Load a ROM to inspect live instructions", 1, t->text_dim);
        return;
    }

    const int visible_lines = 14;
    int start_pc = (int)st->chip8.pc - 8;
    if (start_pc < CHIP8_ROM_START_ADDR)
        start_pc = CHIP8_ROM_START_ADDR;
    if (start_pc + visible_lines * 2 > CHIP8_MEMORY_SIZE)
        start_pc = CHIP8_MEMORY_SIZE - visible_lines * 2;

    for (int i = 0; i < visible_lines; i++) {
        uint16_t addr = (uint16_t)(start_pc + i * 2);
        if (addr + 1 >= CHIP8_MEMORY_SIZE)
            break;
        uint16_t op = (uint16_t)((st->chip8.memory[addr] << 8) | st->chip8.memory[addr + 1]);
        bool is_pc = (addr == st->chip8.pc);

        SDL_Rect row = {box.x + 6, box.y + 32 + i * 19, box.w - 12, 17};
        if (is_pc)
            draw_box(r, row, t->panel_alt, t->accent);

        char asm_str[64];
        chip8_format_opcode(op, asm_str, sizeof(asm_str));
        char line[96];
        snprintf(line, sizeof(line), "%s 0x%03X:  %04X   ->  %s",
                 is_pc ? ">" : " ", addr, op, asm_str);
        gui_draw_text(r, row.x + 6, row.y + 5, line, 1,
                      is_pc ? t->accent : t->text);
    }
}

static void draw_timer_bar(SDL_Renderer *r, int x, int y, int w, uint8_t val,
                           SDL_Color fill, const GuiTheme *t)
{
    SDL_Rect bg = {x, y, w, 10};
    draw_box(r, bg, t->bg, t->border);
    if (val > 0) {
        int fw = (val * (w - 2)) / 255;
        if (fw < 2)
            fw = 2;
        SDL_Rect fg = {x + 1, y + 1, fw, 8};
        set_color(r, fill);
        SDL_RenderFillRect(r, &fg);
    }
}

static void draw_debugger(SDL_Renderer *r, const GuiState *st, const GuiTheme *t)
{
    SDL_Rect panel = {GUI_RIGHT_X, GUI_HEADER_HEIGHT, GUI_RIGHT_WIDTH,
                      GUI_WINDOW_HEIGHT - GUI_HEADER_HEIGHT};
    draw_box(r, panel, t->panel, t->border);

    // 1. Special Registers card
    SDL_Rect spec = {932, 60, 336, 140};
    draw_box(r, spec, t->bg, t->border);
    gui_draw_text(r, spec.x + 10, spec.y + 10, "CPU REGISTERS", 1, t->accent);

    uint16_t cur_op = 0;
    if (st->chip8.pc + 1 < CHIP8_MEMORY_SIZE)
        cur_op = (uint16_t)((st->chip8.memory[st->chip8.pc] << 8)
                            | st->chip8.memory[st->chip8.pc + 1]);

    char line[64];
    snprintf(line, sizeof(line), "PC : 0x%03X       I  : 0x%03X", st->chip8.pc, st->chip8.I);
    gui_draw_text(r, spec.x + 12, spec.y + 34, line, 1, t->text);

    snprintf(line, sizeof(line), "SP : 0x%X         OP : 0x%04X", st->chip8.sp, cur_op);
    gui_draw_text(r, spec.x + 12, spec.y + 54, line, 1, t->text);

    snprintf(line, sizeof(line), "DT : %3u (0x%02X)", st->chip8.delay_timer, st->chip8.delay_timer);
    gui_draw_text(r, spec.x + 12, spec.y + 82, line, 1, t->text);
    draw_timer_bar(r, spec.x + 148, spec.y + 81, 174, st->chip8.delay_timer, t->accent, t);

    snprintf(line, sizeof(line), "ST : %3u (0x%02X)", st->chip8.sound_timer, st->chip8.sound_timer);
    gui_draw_text(r, spec.x + 12, spec.y + 108, line, 1,
                  st->chip8.sound_timer > 0 ? t->danger : t->text);
    draw_timer_bar(r, spec.x + 148, spec.y + 107, 174, st->chip8.sound_timer, t->danger, t);

    // 2. General Registers V0..VF
    SDL_Rect regs = {932, 212, 336, 232};
    draw_box(r, regs, t->bg, t->border);
    gui_draw_text(r, regs.x + 10, regs.y + 10, "GENERAL REGISTERS (V0 - VF)", 1, t->accent);

    for (int i = 0; i < 8; i++) {
        int y = regs.y + 34 + i * 24;
        snprintf(line, sizeof(line), "V%X: 0x%02X (%3u)", i, st->chip8.V[i], st->chip8.V[i]);
        gui_draw_text(r, regs.x + 12, y, line, 1,
                      st->chip8.V[i] ? t->text : t->text_dim);

        int j = i + 8;
        snprintf(line, sizeof(line), "V%X: 0x%02X (%3u)", j, st->chip8.V[j], st->chip8.V[j]);
        SDL_Color col = (j == 0xF && st->chip8.V[j]) ? t->accent
                        : (st->chip8.V[j] ? t->text : t->text_dim);
        gui_draw_text(r, regs.x + 178, y, line, 1, col);
    }

    // 3. Call Stack
    SDL_Rect stk = {932, 456, 336, 216};
    draw_box(r, stk, t->bg, t->border);
    gui_draw_text(r, stk.x + 10, stk.y + 10, "CALL STACK (16 LEVELS)", 1, t->accent);

    for (int i = 0; i < 8; i++) {
        int y = stk.y + 34 + i * 22;
        bool active_l = (i < st->chip8.sp);
        snprintf(line, sizeof(line), "[%2d]: 0x%03X", i, st->chip8.stack[i]);
        gui_draw_text(r, stk.x + 14, y, line, 1, active_l ? t->success : t->text_dim);

        int j = i + 8;
        bool active_r = (j < st->chip8.sp);
        snprintf(line, sizeof(line), "[%2d]: 0x%03X", j, st->chip8.stack[j]);
        gui_draw_text(r, stk.x + 180, y, line, 1, active_r ? t->success : t->text_dim);
    }

    // 4. Shortcuts legend
    SDL_Rect leg = {932, 684, 336, 62};
    draw_box(r, leg, t->bg, t->border);
    gui_draw_text(r, leg.x + 10, leg.y + 12, "SPACE:Pause  N:Step  BKSP:Reset", 1, t->text_dim);
    gui_draw_text(r, leg.x + 10, leg.y + 34, "T:Theme  M:Mute  +/-:Spd  ESC:Quit", 1, t->text_dim);
}

void gui_render(SDL_Renderer *r, const GuiState *state)
{
    if (r == NULL || state == NULL)
        return;

    const GuiTheme *theme = gui_get_theme(state->theme_idx);
    set_color(r, theme->bg);
    SDL_RenderClear(r);

    draw_header(r, state, theme);
    draw_rom_browser(r, state, theme);
    draw_chip8_screen(r, state, theme);
    draw_toolbar(r, state, theme);
    draw_disassembler(r, state, theme);
    draw_debugger(r, state, theme);

    SDL_RenderPresent(r);
}
