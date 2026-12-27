/* PROJECT CARL - native build. Entry point shared by every platform. */
#include "pc.h"

#ifdef PC_WINDOWS
#include <windows.h>
#endif

#include <stdlib.h>
#include <string.h>

int pc_platform_main(int argc, char **argv);

void write_ppm(const char *path, Renderer *r)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", r->w, r->h);
    fwrite(r->color, 1, (size_t)r->w * r->h * 3, f);
    fclose(f);
}

static int pc_setup(int argc, char **argv)
{
    int width = 1280;
    int height = 720;
    int frames = 0;
    const char *shot = NULL;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) width = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) height = atoi(argv[++i]);
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) frames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shot = argv[++i];
    }

    if (width < 320) width = 320;
    if (height < 240) height = 240;

    if (!render_init(&g_render, width, height))
    {
        fprintf(stderr, "PROJECT CARL: could not allocate the framebuffer\n");
        return 1;
    }

    game_init();
    printf("PROJECT CARL - native build\n");
    printf("  renderer: %dx%d software rasterizer\n", width, height);
    printf("  subject : %s\n", g_subject.id);

    if (shot)
    {
        game_set_headless(1);
        int total = frames > 0 ? frames : 300;
        float dt = 1.0f / 60.0f;
        for (int i = 0; i < total; i++)
        {
            game_demo_step(dt);
            game_update(dt);
            game_render();
        }
        write_ppm(shot, &g_render);
        printf("  screenshot: %s\n", shot);
        printf("  blood %.0f ml   status %s\n", g_subject.blood_ml, sim_status_line(&g_subject));
    }

    return 0;
}

#ifdef PC_WINDOWS
int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR cmd, int show)
{
    (void)a; (void)b; (void)cmd; (void)show;
    int argc = 0;
    if (pc_setup(argc, NULL) != 0) return 1;
    return pc_platform_main(argc, NULL);
}
#else
int main(int argc, char **argv)
{
    if (pc_setup(argc, argv) != 0) return 1;
    return pc_platform_main(argc, argv);
}
#endif
