/* PROJECT CARL - native build. Windows platform: Win32 window + GDI blit. */
#include <windows.h>
#include "pc.h"

#include <stdio.h>
#include <stdlib.h>

static int g_keys[64];
static int g_mouse_buttons;
static int g_prev_buttons;
static float g_mouse_dx, g_mouse_dy;
static int g_close;
static int g_recreate;
static POINT g_last_cursor;
static int g_last_valid;
static int g_shot_taken;
static int g_shot_counter;

int game_input_key(int key)
{
    if (key <= 0 || key >= 64) return 0;
    return g_keys[key];
}

int game_input_mouse(void) { return g_mouse_buttons; }

void game_input_mouse_delta(float *dx, float *dy)
{
    *dx = g_mouse_dx;
    *dy = g_mouse_dy;
    g_mouse_dx = 0.0f;
    g_mouse_dy = 0.0f;
}

int game_should_close(void) { return g_close; }
void game_request_close(void) { g_close = 1; }
void game_set_headless(int headless) { (void)headless; }
int game_is_headless(void) { return 0; }
static void write_bmp(const char *path, const unsigned char *rgb, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;

    int row = (w * 3 + 3) & ~3;
    int image_size = row * h;
    unsigned char header[54];
    memset(header, 0, sizeof(header));
    header[0] = 'B'; header[1] = 'M';
    header[2] = (unsigned char)(image_size & 0xff);
    header[3] = (unsigned char)((image_size >> 8) & 0xff);
    header[4] = (unsigned char)((image_size >> 16) & 0xff);
    header[5] = (unsigned char)((image_size >> 24) & 0xff);
    header[10] = 54;
    header[14] = 40;
    header[18] = (unsigned char)(w & 0xff);
    header[19] = (unsigned char)((w >> 8) & 0xff);
    header[22] = (unsigned char)(h & 0xff);
    header[23] = (unsigned char)((h >> 8) & 0xff);
    header[26] = 1;
    header[28] = 24;
    header[34] = (unsigned char)(image_size & 0xff);
    header[35] = (unsigned char)((image_size >> 8) & 0xff);
    header[36] = (unsigned char)((image_size >> 16) & 0xff);
    header[37] = (unsigned char)((image_size >> 24) & 0xff);
    fwrite(header, 1, sizeof(header), f);

    unsigned char *line = (unsigned char *)malloc((size_t)row);
    if (!line) { fclose(f); return; }
    for (int y = h - 1; y >= 0; y--)
    {
        const unsigned char *src = rgb + (size_t)y * w * 3;
        for (int x = 0; x < w; x++)
        {
            line[x * 3 + 0] = src[x * 3 + 2];
            line[x * 3 + 1] = src[x * 3 + 1];
            line[x * 3 + 2] = src[x * 3 + 0];
        }
        for (int x = w * 3; x < row; x++) line[x] = 0;
        fwrite(line, 1, (size_t)row, f);
    }
    free(line);
    fclose(f);
}

void game_screenshot(const char *path)
{
    if (!path) return;
    write_bmp(path, g_render.color, g_render.w, g_render.h);
}

static int map_vk(WPARAM vk)
{
    switch (vk)
    {
        case 'W': return PC_KEY_W;
        case 'A': return PC_KEY_A;
        case 'S': return PC_KEY_S;
        case 'D': return PC_KEY_D;
        case 'R': return PC_KEY_R;
        case 'M': return PC_KEY_M;
        case 'H': return PC_KEY_H;
        case 'Z': return PC_KEY_Z;
        case 'E': return PC_KEY_E;
        case 'F': return PC_KEY_F;
        case 'G': return PC_KEY_G;
        case 'C': return PC_KEY_C;
        case 'N': return PC_KEY_N;
        case 'X': return PC_KEY_X;
        case 'V': return PC_KEY_V;
        case 'B': return PC_KEY_B;
        case VK_F12: return PC_KEY_F12;
        case VK_SPACE: return PC_KEY_SPACE;
        case VK_SHIFT: return PC_KEY_SHIFT;
        case VK_CONTROL: return PC_KEY_CTRL;
        case VK_ESCAPE: return PC_KEY_ESC;
        case VK_F1: return PC_KEY_F1;
        case '1': return PC_KEY_1;
        case '2': return PC_KEY_2;
        case '3': return PC_KEY_3;
        case '4': return PC_KEY_4;
        case '5': return PC_KEY_5;
        case '6': return PC_KEY_6;
        default: return 0;
    }
}

static void center_cursor(HWND hwnd)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    POINT c;
    c.x = (rc.right - rc.left) / 2;
    c.y = (rc.bottom - rc.top) / 2;
    ClientToScreen(hwnd, &c);
    SetCursorPos(c.x, c.y);
    g_last_cursor = c;
    g_last_valid = 1;
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
        case WM_CLOSE:
            g_close = 1;
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            g_recreate = 1;
            return 0;
        case WM_KEYDOWN:
        {
            int key = map_vk(wp);
            if (key) g_keys[key] = 1;
            if (wp == VK_ESCAPE)
            {
                if (GetCapture() == hwnd) ReleaseCapture();
                else { SetCapture(hwnd); center_cursor(hwnd); }
            }
            return 0;
        }
        case WM_KEYUP:
        {
            int key = map_vk(wp);
            if (key) g_keys[key] = 0;
            return 0;
        }
        case WM_LBUTTONDOWN: g_mouse_buttons |= 1; SetCapture(hwnd); return 0;
        case WM_LBUTTONUP:   g_mouse_buttons &= ~1; return 0;
        case WM_RBUTTONDOWN: g_mouse_buttons |= 2; return 0;
        case WM_RBUTTONUP:   g_mouse_buttons &= ~2; return 0;
        case WM_MOUSEMOVE:
        {
            POINT p;
            GetCursorPos(&p);
            if (g_last_valid)
            {
                g_mouse_dx += (float)(p.x - g_last_cursor.x);
                g_mouse_dy += (float)(p.y - g_last_cursor.y);
            }
            g_last_cursor = p;
            center_cursor(hwnd);
            return 0;
        }
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE) { g_mouse_buttons = 0; }
            else { SetCapture(hwnd); center_cursor(hwnd); }
            return 0;
        default:
            break;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int pc_platform_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    HINSTANCE instance = GetModuleHandle(NULL);
    WNDCLASSEX wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_CROSS);
    wc.lpszClassName = "ProjectCarlNative";
    RegisterClassEx(&wc);

    RECT rect;
    rect.left = 0; rect.top = 0; rect.right = 1280; rect.bottom = 720;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowEx(0, wc.lpszClassName, "PROJECT CARL", WS_OVERLAPPEDWINDOW,
                               CW_USEDEFAULT, CW_USEDEFAULT,
                               rect.right - rect.left, rect.bottom - rect.top,
                               NULL, NULL, instance, NULL);
    if (!hwnd)
    {
        MessageBoxA(NULL, "Could not create the PROJECT CARL window.", "PROJECT CARL", MB_ICONERROR);
        return 1;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    int w = 1280, h = 720;
    unsigned char *buffer = (unsigned char *)malloc((size_t)w * h * 4);
    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetForegroundWindow(hwnd);
    SetCapture(hwnd);
    center_cursor(hwnd);

    LARGE_INTEGER freq, counter, previous;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&previous);

    MSG msg;

    while (!g_close)
    {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) g_close = 1;
        }

        if (g_recreate)
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int nw = rc.right - rc.left, nh = rc.bottom - rc.top;
            if (nw > 0 && nh > 0 && (nw != w || nh != h))
            {
                w = nw; h = nh;
                render_free(&g_render);
                render_init(&g_render, w, h);
                free(buffer);
                buffer = (unsigned char *)malloc((size_t)w * h * 4);
                bmi.bmiHeader.biWidth = w;
                bmi.bmiHeader.biHeight = -h;
            }
            g_recreate = 0;
        }

        QueryPerformanceCounter(&counter);
        double delta = (double)(counter.QuadPart - previous.QuadPart) / (double)freq.QuadPart;
        previous = counter;
        if (delta > 0.1) delta = 0.1;

        if (game_input_key(PC_KEY_F12) && !g_shot_taken)
        {
            g_shot_taken = 1;
            char name[64];
            snprintf(name, sizeof(name), "ProjectCarl-%04d.bmp", g_shot_counter++);
            game_screenshot(name);
        }
        else if (!game_input_key(PC_KEY_F12))
        {
            g_shot_taken = 0;
        }

        int buttons = g_mouse_buttons;
        if (buttons & 1) game_fire_weapon();
        if ((buttons & 2) && !(g_prev_buttons & 2)) game_alt_fire();
        g_prev_buttons = buttons;

        game_update((float)delta);
        game_render();

        size_t pixels = (size_t)w * h;
        for (size_t i = 0; i < pixels; i++)
        {
            buffer[i * 4 + 0] = g_render.color[i * 3 + 2];
            buffer[i * 4 + 1] = g_render.color[i * 3 + 1];
            buffer[i * 4 + 2] = g_render.color[i * 3 + 0];
            buffer[i * 4 + 3] = 255;
        }

        HDC dc = GetDC(hwnd);
        SetDIBitsToDevice(dc, 0, 0, w, h, 0, 0, 0, h, buffer, &bmi, DIB_RGB_COLORS);
        ReleaseDC(hwnd, dc);

        Sleep(1);
    }

    free(buffer);
    return 0;
}
