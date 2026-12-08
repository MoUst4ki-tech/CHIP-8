#include <criterion/criterion.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "gui.h"

Test(format_opcode, null_and_zero_size_are_safe)
{
    char buf[8] = "keep";

    chip8_format_opcode(0x00E0, NULL, 16);
    chip8_format_opcode(0x00E0, buf, 0);
    cr_assert_str_eq(buf, "keep");
}

Test(gui_roms, scans_project_roms_sorted)
{
    GuiRomList list;

    gui_scan_roms(&list, "roms");
    cr_assert_geq(list.count, 8);
    for (int i = 1; i < list.count; i++)
        cr_assert_leq(strcmp(list.entries[i - 1].label, list.entries[i].label), 0);
}

Test(gui_roms, null_and_missing_dir_are_safe)
{
    GuiRomList list;

    gui_scan_roms(NULL, "roms");
    gui_scan_roms(&list, NULL);
    cr_assert_eq(list.count, 0);

    gui_scan_roms(&list, "/tmp/chip8_nonexistent_roms_dir_xyz");
    cr_assert_eq(list.count, 0);
}

Test(gui_roms, handles_root_files_non_ch8_broken_symlink_fifo_and_max_cap)
{
    const char *dir = "/tmp/chip8_gui_scan_edge";
    char path[256];

    mkdir(dir, 0755);

    // Non-.ch8 files (short and long)
    snprintf(path, sizeof(path), "%s/a.c", dir);
    FILE *f = fopen(path, "wb");
    cr_assert_not_null(f);
    fclose(f);

    snprintf(path, sizeof(path), "%s/readme.txt", dir);
    f = fopen(path, "wb");
    cr_assert_not_null(f);
    fclose(f);

    // Broken symlink (stat fails)
    char bad_link[256];
    snprintf(bad_link, sizeof(bad_link), "%s/broken.ch8", dir);
    unlink(bad_link);
    cr_assert_eq(symlink("/tmp/chip8_does_not_exist_target", bad_link), 0);

    // Non-regular file (FIFO)
    char fifo_path[256];
    snprintf(fifo_path, sizeof(fifo_path), "%s/pipe.ch8", dir);
    unlink(fifo_path);
    cr_assert_eq(mkfifo(fifo_path, 0644), 0);

    // Single .ch8 directly in root_dir (no prefix, count == 1 -> no qsort)
    char one_rom[256];
    snprintf(one_rom, sizeof(one_rom), "%s/solo.ch8", dir);
    f = fopen(one_rom, "wb");
    cr_assert_not_null(f);
    fclose(f);

    GuiRomList list;
    gui_scan_roms(&list, dir);
    cr_assert_eq(list.count, 1);
    cr_assert_str_eq(list.entries[0].label, "solo");

    // Fill beyond GUI_MAX_ROMS to test cap
    for (int i = 0; i < GUI_MAX_ROMS + 2; i++) {
        snprintf(path, sizeof(path), "%s/r%03d.ch8", dir, i);
        f = fopen(path, "wb");
        cr_assert_not_null(f);
        fclose(f);
    }

    gui_scan_roms(&list, dir);
    cr_assert_eq(list.count, GUI_MAX_ROMS);

    // Cleanup
    for (int i = 0; i < GUI_MAX_ROMS + 2; i++) {
        snprintf(path, sizeof(path), "%s/r%03d.ch8", dir, i);
        unlink(path);
    }
    unlink(one_rom);
    unlink(fifo_path);
    unlink(bad_link);
    snprintf(path, sizeof(path), "%s/a.c", dir);
    unlink(path);
    snprintf(path, sizeof(path), "%s/readme.txt", dir);
    unlink(path);
    rmdir(dir);
}

Test(gui_state, themes_wrap_positive_and_negative)
{
    cr_assert_str_eq(gui_get_theme(0)->name, "Classic");
    cr_assert_str_eq(gui_get_theme(GUI_THEME_COUNT)->name, "Classic");
    cr_assert_str_eq(gui_get_theme(-1)->name, "Cyber");
}

Test(gui_state, null_safety_on_all_mutators)
{
    gui_state_init(NULL, "roms");
    cr_assert_not(gui_state_load_rom(NULL, "roms/test/2-ibm-logo.ch8"));
    cr_assert_not(gui_state_select_rom(NULL, 0));
    gui_state_reset(NULL);
    gui_state_step(NULL);
    gui_state_toggle_pause(NULL);
    gui_state_toggle_mute(NULL);
    gui_state_adjust_speed(NULL, 2);
    gui_state_next_theme(NULL);
    gui_state_scroll(NULL, 1);
    cr_assert(true);
}

Test(gui_state, lifecycle_load_step_reset_pause_mute_speed_theme_scroll)
{
    GuiState st;

    gui_state_init(&st, "roms");
    cr_assert_not(st.rom_loaded);
    cr_assert(st.paused);
    cr_assert(st.running);
    cr_assert_eq(st.selected_rom, -1);

    // Actions while no ROM loaded are no-ops
    gui_state_reset(&st);
    gui_state_step(&st);
    gui_state_toggle_pause(&st);
    cr_assert_not(st.rom_loaded);

    // Invalid loads and selections
    cr_assert_not(gui_state_load_rom(&st, NULL));
    cr_assert_not(gui_state_load_rom(&st, "no_slash_nonexistent.ch8"));
    cr_assert_not(gui_state_load_rom(&st, "roms/no_such_rom.ch8"));
    cr_assert_not(gui_state_select_rom(&st, -1));
    cr_assert_not(gui_state_select_rom(&st, st.roms.count));

    // Select a ROM from scanned list
    cr_assert(gui_state_select_rom(&st, 0));
    cr_assert(st.rom_loaded);
    cr_assert_not(st.paused);
    cr_assert_eq(st.selected_rom, 0);

    // Load a ROM outside the scanned list -> selected_rom == -1
    const char *ext = "/tmp/chip8_gui_ext.ch8";
    const uint8_t prog[] = {0x60, 0x42, 0x12, 0x00};
    FILE *f = fopen(ext, "wb");
    cr_assert_not_null(f);
    cr_assert_eq(fwrite(prog, 1, sizeof(prog), f), sizeof(prog));
    fclose(f);

    cr_assert(gui_state_load_rom(&st, ext));
    cr_assert_eq(st.selected_rom, -1);

    // Step with timers == 0 and timers > 0
    gui_state_step(&st);
    cr_assert(st.paused);
    cr_assert_eq(st.chip8.V[0], 0x42);

    st.chip8.delay_timer = 3;
    st.chip8.sound_timer = 2;
    gui_state_step(&st);
    cr_assert_eq(st.chip8.delay_timer, 2);
    cr_assert_eq(st.chip8.sound_timer, 1);

    // Reset reloads ROM
    gui_state_reset(&st);
    cr_assert_not(st.paused);
    cr_assert_eq(st.chip8.V[0], 0);
    unlink(ext);

    // Pause / resume & mute / unmute
    gui_state_toggle_pause(&st);
    cr_assert(st.paused);
    gui_state_toggle_pause(&st);
    cr_assert_not(st.paused);

    gui_state_toggle_mute(&st);
    cr_assert(st.muted);
    gui_state_toggle_mute(&st);
    cr_assert_not(st.muted);

    // Speed clamping
    gui_state_adjust_speed(&st, -100);
    cr_assert_eq(st.cycles_per_frame, GUI_MIN_SPEED);
    gui_state_adjust_speed(&st, 100);
    cr_assert_eq(st.cycles_per_frame, GUI_MAX_SPEED);
    gui_state_adjust_speed(&st, -10);
    cr_assert_eq(st.cycles_per_frame, GUI_MAX_SPEED - 10);

    // Theme cycling
    gui_state_next_theme(&st);
    cr_assert_eq(st.theme_idx, 1);

    // Scroll when count <= visible (clamps to 0)
    gui_state_scroll(&st, 5);
    cr_assert_eq(st.scroll_offset, 0);
    gui_state_scroll(&st, -5);
    cr_assert_eq(st.scroll_offset, 0);

    // Scroll when count > visible
    st.roms.count = GUI_ROM_VISIBLE_ROWS + 5;
    gui_state_scroll(&st, 3);
    cr_assert_eq(st.scroll_offset, 3);
    gui_state_scroll(&st, 100);
    cr_assert_eq(st.scroll_offset, 5);
    gui_state_scroll(&st, -100);
    cr_assert_eq(st.scroll_offset, 0);
}

Test(gui_state, button_and_keypad_geometry)
{
    SDL_Rect bad_neg = gui_button_rect((GuiButtonId)-1);
    SDL_Rect bad_hi  = gui_button_rect(GUI_BTN_COUNT);
    SDL_Rect play    = gui_button_rect(GUI_BTN_PLAY_PAUSE);

    cr_assert_eq(bad_neg.w, 0);
    cr_assert_eq(bad_hi.w, 0);
    cr_assert_gt(play.w, 0);

    SDL_Rect k0 = gui_keypad_rect(0, 0);
    cr_assert_eq(k0.w, GUI_KEYPAD_CELL_W);
    cr_assert_eq(gui_keypad_value(0, 0), 0x1);
    cr_assert_eq(gui_keypad_value(3, 1), 0x0);
    cr_assert_eq(gui_keypad_value(3, 3), 0xF);
    cr_assert_eq(gui_keypad_value(-1, 0), -1);
    cr_assert_eq(gui_keypad_value(4, 0), -1);
    cr_assert_eq(gui_keypad_value(0, -1), -1);
    cr_assert_eq(gui_keypad_value(0, 4), -1);
}
