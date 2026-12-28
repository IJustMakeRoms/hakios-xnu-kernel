/*
 * HakiOS SM-T510 display frame viewer.
 *
 * Converts a captured raw framebuffer into a PPM image for browser/desktop
 * inspection. This is an offline file converter, not a panel or DECON driver.
 *
 * Build:
 *   cc -std=c11 -Wall -Wextra -Werror -O2 workbench/exynos_display_frame.c -o exynos-frame
 *
 * Usage:
 *   ./exynos-frame rgb888 frame.raw STRIDE output.ppm
 *   ./exynos-frame xrgb8888-le frame.raw STRIDE output.ppm
 *
 * The input must be exactly one 1200x1920 frame. STRIDE is bytes per row.
 * xrgb8888-le memory order is B,G,R,X (little-endian XRGB8888).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../drivers/board/exynos_display_mode.h"

#define WIDTH EXYNOS_HX8279D_WIDTH
#define HEIGHT EXYNOS_HX8279D_HEIGHT

enum pixel_format { FORMAT_RGB888, FORMAT_XRGB8888_LE };

static int parse_stride(const char *s, uint32_t *value)
{
    char *end = NULL;
    unsigned long n;
    if (!s || !*s || *s == '-') return 0;
    n = strtoul(s, &end, 10);
    if (!end || *end || n > UINT32_MAX) return 0;
    *value = (uint32_t)n;
    return 1;
}

static int convert(const char *input, enum pixel_format format,
                   uint32_t stride, const char *output)
{
    const uint32_t bpp = format == FORMAT_RGB888 ? 3u : 4u;
    const uint64_t min_stride = (uint64_t)WIDTH * bpp;
    const uint64_t input_bytes = (uint64_t)stride * HEIGHT;
    FILE *in = NULL, *out = NULL;
    uint8_t *row = NULL;
    uint32_t y, x;
    int ok = 0;

    if ((uint64_t)stride < min_stride || input_bytes > SIZE_MAX) {
        fputs("Invalid stride or frame size.\n", stderr);
        return 0;
    }

    in = fopen(input, "rb");
    if (!in) { perror(input); goto done; }
    if (fseek(in, 0, SEEK_END) != 0) goto done;
    {
        long size = ftell(in);
        if (size < 0 || (uint64_t)size != input_bytes) {
            fprintf(stderr, "Input size mismatch: expected %llu bytes.\n",
                    (unsigned long long)input_bytes);
            goto done;
        }
    }
    if (fseek(in, 0, SEEK_SET) != 0) goto done;

    out = fopen(output, "wb");
    if (!out) { perror(output); goto done; }
    if (fprintf(out, "P6\n%u %u\n255\n", WIDTH, HEIGHT) < 0) goto done;

    row = (uint8_t *)malloc(stride);
    if (!row) { fputs("Out of memory.\n", stderr); goto done; }

    for (y = 0; y < HEIGHT; ++y) {
        if (fread(row, 1, stride, in) != stride) {
            fputs("Short read while converting frame.\n", stderr);
            goto done;
        }
        for (x = 0; x < WIDTH; ++x) {
            uint8_t rgb[3];
            const uint8_t *p = row + (size_t)x * bpp;
            if (format == FORMAT_RGB888) {
                rgb[0] = p[0]; rgb[1] = p[1]; rgb[2] = p[2];
            } else {
                rgb[0] = p[2]; rgb[1] = p[1]; rgb[2] = p[0];
            }
            if (fwrite(rgb, 1, sizeof(rgb), out) != sizeof(rgb)) {
                fputs("Could not write output image.\n", stderr);
                goto done;
            }
        }
    }
    if (fflush(out) != 0) goto done;
    ok = 1;

done:
    free(row);
    if (in && fclose(in) != 0) ok = 0;
    if (out && fclose(out) != 0) ok = 0;
    return ok;
}

int main(int argc, char **argv)
{
    enum pixel_format format;
    uint32_t stride;
    if (argc != 5 || !parse_stride(argc == 5 ? argv[3] : NULL, &stride) ||
        (strcmp(argv[1], "rgb888") != 0 &&
         strcmp(argv[1], "xrgb8888-le") != 0)) {
        fprintf(stderr,
                "Usage: %s <rgb888|xrgb8888-le> input.raw STRIDE output.ppm\n",
                argv[0]);
        return 2;
    }
    format = strcmp(argv[1], "rgb888") == 0 ?
             FORMAT_RGB888 : FORMAT_XRGB8888_LE;
    if (!convert(argv[2], format, stride, argv[4])) return 1;
    printf("Converted one %ux%u %s frame (stride %u) to %s.\n",
           WIDTH, HEIGHT, argv[1], stride, argv[4]);
    return 0;
}
