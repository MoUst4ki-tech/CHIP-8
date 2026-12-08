#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "chip8.h"

static int run_cmd_exit_code(const char *cmd)
{
    int status = system(cmd);

    cr_assert_neq(status, -1);
    cr_assert(WIFEXITED(status));
    return WEXITSTATUS(status);
}

Test(cli, missing_argument_returns_84)
{
    int code = run_cmd_exit_code("./chip8 2>/dev/null");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, too_many_arguments_returns_84)
{
    int code = run_cmd_exit_code(
        "SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 1s "
        "./chip8 roms/test/1-chip8-logo.ch8 extra_arg 2>/dev/null"
    );

    cr_assert_eq(code, EXIT_VALUE,
                 "Extra unexpected arguments should return %d (got %d)",
                 EXIT_VALUE, code);
}

Test(cli, nonexistent_rom_returns_84)
{
    int code = run_cmd_exit_code("./chip8 roms/no_such_rom.ch8 2>/dev/null");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, directory_as_rom_returns_84)
{
    int code = run_cmd_exit_code("./chip8 roms 2>/dev/null");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, oversized_rom_returns_84)
{
    const char *path = "/tmp/chip8_cli_oversized.ch8";
    const size_t over_size = (CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 10;
    uint8_t buf[(CHIP8_MEMORY_SIZE - CHIP8_ROM_START_ADDR) + 10];
    FILE *f = fopen(path, "wb");

    cr_assert_not_null(f);
    memset(buf, 0x00, over_size);
    cr_assert_eq(fwrite(buf, 1, over_size, f), over_size);
    fclose(f);

    int code = run_cmd_exit_code("./chip8 /tmp/chip8_cli_oversized.ch8 2>/dev/null");
    unlink(path);
    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, valid_rom_runs_without_crashing)
{
    int code = run_cmd_exit_code(
        "SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 0.2s "
        "./chip8 roms/test/1-chip8-logo.ch8 2>/dev/null"
    );

    // timeout returns 124 when the emulator stays alive normally
    cr_assert_eq(code, 124);
}

Test(cli, decompile_valid_rom_returns_0)
{
    int code = run_cmd_exit_code("./chip8 -d roms/test/2-ibm-logo.ch8 >/dev/null 2>&1");

    cr_assert_eq(code, 0);
}

Test(cli, decompile_nonexistent_rom_returns_84)
{
    int code = run_cmd_exit_code("./chip8 -d roms/no_such_rom.ch8 >/dev/null 2>&1");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, decompile_directory_returns_84)
{
    int code = run_cmd_exit_code("./chip8 -d roms >/dev/null 2>&1");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, unknown_flag_returns_84)
{
    int code = run_cmd_exit_code("./chip8 -x roms/test/2-ibm-logo.ch8 >/dev/null 2>&1");

    cr_assert_eq(code, EXIT_VALUE);
}

Test(cli, gui_no_rom_runs_without_crashing)
{
    int code = run_cmd_exit_code(
        "SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 0.2s "
        "./chip8 --gui >/dev/null 2>&1"
    );

    cr_assert_eq(code, 124);
}

Test(cli, gui_with_valid_rom_runs_without_crashing)
{
    int code = run_cmd_exit_code(
        "SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 0.2s "
        "./chip8 --gui roms/test/2-ibm-logo.ch8 >/dev/null 2>&1"
    );

    cr_assert_eq(code, 124);
}

Test(cli, gui_with_nonexistent_rom_returns_84)
{
    int code = run_cmd_exit_code(
        "SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "
        "./chip8 --gui roms/no_such_rom.ch8 >/dev/null 2>&1"
    );

    cr_assert_eq(code, EXIT_VALUE);
}
