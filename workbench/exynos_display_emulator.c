/*
 * HakiOS SM-T510 HX8279D framebuffer simulator.
 *
 * Host-side visual test-pattern generator. It renders a PPM image using the
 * real panel geometry from exynos_hx8279d.h. It does not emulate Exynos
 * timing, DSI packets, DECON scanout, or the physical panel.
 *
 * Build:
 *   cc -std=c11 -Wall -Wextra -Werror -O2 workbench/exynos_display_emulator.c -o exynos-display
 * Run:
 *   ./exynos-display hakios-display.ppm
 * Open the PPM with GIMP, Krita, ImageMagick, or convert it to PNG:
 *   magick hakios-display.ppm hakios-display.png
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../drivers/board/exynos_display_mode.h"

#define WIDTH EXYNOS_HX8279D_WIDTH
#define HEIGHT EXYNOS_HX8279D_HEIGHT

typedef struct { uint8_t r, g, b; } rgb_t;
static rgb_t fb[WIDTH * HEIGHT];

static void pixel(int x, int y, rgb_t c)
{
    if (x >= 0 && x < (int)WIDTH && y >= 0 && y < (int)HEIGHT)
        fb[(size_t)y * WIDTH + (size_t)x] = c;
}

static void rect(int x, int y, int w, int h, rgb_t c)
{
    int yy, xx;
    for (yy = y; yy < y + h; ++yy)
        for (xx = x; xx < x + w; ++xx)
            pixel(xx, yy, c);
}

static void line(int x0, int y0, int x1, int y1, rgb_t c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
}

static void pattern(void)
{
    static const rgb_t bars[8] = {
        {255,255,255}, {255,255,0}, {0,255,255}, {0,255,0},
        {255,0,255}, {255,0,0}, {0,0,255}, {16,16,16}
    };
    unsigned x, y, i;
    rect(0, 0, WIDTH, HEIGHT, (rgb_t){12, 16, 24});

    /* Eight broadcast-style colour bars. */
    for (i = 0; i < 8; ++i)
        rect((int)(i * WIDTH / 8), 0, (int)(WIDTH / 8), 300, bars[i]);

    /* Smooth grayscale ramp. */
    for (x = 0; x < WIDTH; ++x) {
        uint8_t v = (uint8_t)((x * 255u) / (WIDTH - 1u));
        rect((int)x, 330, 1, 130, (rgb_t){v, v, v});
    }

    /* RGB ramps, separated into three bands. */
    for (x = 0; x < WIDTH; ++x) {
        uint8_t v = (uint8_t)((x * 255u) / (WIDTH - 1u));
        rect((int)x, 490, 1, 100, (rgb_t){v, 0, 0});
        rect((int)x, 600, 1, 100, (rgb_t){0, v, 0});
        rect((int)x, 710, 1, 100, (rgb_t){0, 0, v});
    }

    /* Checkerboard and one-pixel alternating lines for scaling/alias checks. */
    for (y = 850; y < 1250; ++y)
        for (x = 80; x < WIDTH - 80; ++x) {
            unsigned q = ((x / 16u) ^ (y / 16u)) & 1u;
            pixel((int)x, (int)y, q ? (rgb_t){240,240,240} : (rgb_t){20,20,20});
        }
    for (y = 1280; y < 1480; ++y)
        for (x = 80; x < WIDTH - 80; ++x)
            pixel((int)x, (int)y, ((x + y) & 1u) ?
                  (rgb_t){255,255,255} : (rgb_t){0,0,0});

    /* Panel geometry: border, centre crosshair and corner markers. */
    rect(0, 1510, WIDTH, 4, (rgb_t){255,255,255});
    rect(0, HEIGHT - 4, WIDTH, 4, (rgb_t){255,255,255});
    rect(0, 1510, 4, HEIGHT - 1510, (rgb_t){255,255,255});
    rect(WIDTH - 4, 1510, 4, HEIGHT - 1510, (rgb_t){255,255,255});
    line((int)WIDTH / 2, 1515, (int)WIDTH / 2, (int)HEIGHT - 5,
         (rgb_t){255,80,80});
    line(5, (int)HEIGHT - 205, (int)WIDTH - 5, (int)HEIGHT - 205,
         (rgb_t){80,220,255});
    rect(24, 1540, 40, 40, (rgb_t){255,0,0});
    rect((int)WIDTH - 64, 1540, 40, 40, (rgb_t){0,255,0});
    rect(24, (int)HEIGHT - 64, 40, 40, (rgb_t){0,0,255});
    rect((int)WIDTH - 64, (int)HEIGHT - 64, 40, 40, (rgb_t){255,255,0});
}

static int write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    size_t i;
    if (!f) { perror(path); return 0; }
    if (fprintf(f, "P6\n%u %u\n255\n", WIDTH, HEIGHT) < 0) {
        fclose(f); return 0;
    }
    for (i = 0; i < (size_t)WIDTH * HEIGHT; ++i) {
        uint8_t rgb[3] = {fb[i].r, fb[i].g, fb[i].b};
        if (fwrite(rgb, 1, sizeof(rgb), f) != sizeof(rgb)) {
            fclose(f); return 0;
        }
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "hakios-display.ppm";
    const uint32_t stride = WIDTH * 4u;
    const uint64_t frame_bytes = (uint64_t)stride * HEIGHT;

    if (argc > 2 || (argc == 2 &&
        (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0))) {
        printf("Usage: %s [output.ppm]\n", argv[0]);
        return argc > 2 ? 2 : 0;
    }
    if (!exynos_hx8279d_framebuffer_valid(
            EXYNOS7904_FB_HANDOVER_BASE, frame_bytes, stride)) {
        fputs("Panel framebuffer does not fit the declared handover range.\n", stderr);
        return 1;
    }
    pattern();
    if (!write_ppm(out)) {
        fputs("Could not write display image.\n", stderr);
        return 1;
    }
    printf("Rendered %ux%u HX8279D test frame to %s (%llu bytes, RGB PPM).\n",
           WIDTH, HEIGHT, out, (unsigned long long)((uint64_t)WIDTH * HEIGHT * 3u));
    printf("Mode: %u Hz, %u DSI lanes, framebuffer validation: PASS.\n",
           EXYNOS_HX8279D_REFRESH_HZ, EXYNOS_HX8279D_DSI_LANES);
    return 0;
}
