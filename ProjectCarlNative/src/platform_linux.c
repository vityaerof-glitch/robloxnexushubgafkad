/* PROJECT CARL - native build. Headless platform (Linux / CI). */
#include "pc.h"

#include <stdio.h>

int game_input_key(int key)
{
    (void)key;
    return 0;
}

int game_input_mouse(void)
{
    return 0;
}

void game_input_mouse_delta(float *dx, float *dy)
{
    *dx = 0.0f;
    *dy = 0.0f;
}

int game_should_close(void)
{
    return 1;
}

void game_set_headless(int headless)
{
    (void)headless;
}

int game_is_headless(void)
{
    return 1;
}

void game_request_close(void) {}

void game_screenshot(const char *path)
{
    (void)path;
}

int pc_platform_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    printf("  headless build: use --shot <file.ppm> --frames <n> to render frames\n");
    return 0;
}
