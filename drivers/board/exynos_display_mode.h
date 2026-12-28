/*
 * Pure timing and framebuffer checks for the SM-T510 HX8279D panel.
 *
 * No MMIO, clocks, DMA, GPIO, or panel commands are performed here.
 * Values are derived from the gta3xlwifi vendor panel DTS.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_MODE_H
#define HAKIOS_EXYNOS_DISPLAY_MODE_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_hx8279d.h"
#include "exynos_display_hw.h"

#define EXYNOS_HX8279D_H_TOTAL \
    (EXYNOS_HX8279D_WIDTH + EXYNOS_HX8279D_HBP + \
     EXYNOS_HX8279D_HFP + EXYNOS_HX8279D_HSW)
#define EXYNOS_HX8279D_V_TOTAL \
    (EXYNOS_HX8279D_HEIGHT + EXYNOS_HX8279D_VBP + \
     EXYNOS_HX8279D_VFP + EXYNOS_HX8279D_VSW)

/* 1400 x 1964 x 60 Hz = 164.976 MHz nominal pixel clock. */
#define EXYNOS_HX8279D_PIXEL_CLOCK_HZ \
    ((uint64_t)EXYNOS_HX8279D_H_TOTAL * \
     (uint64_t)EXYNOS_HX8279D_V_TOTAL * \
     (uint64_t)EXYNOS_HX8279D_REFRESH_HZ)

#define EXYNOS_FB_BYTES_PER_PIXEL 4u /* candidate XRGB/ARGB8888 layout */

static inline bool
exynos_hx8279d_framebuffer_valid(uint64_t address, uint64_t length,
                                 uint32_t stride_bytes)
{
    uint64_t minimum_stride =
        (uint64_t)EXYNOS_HX8279D_WIDTH * EXYNOS_FB_BYTES_PER_PIXEL;
    uint64_t required;

    if (stride_bytes < minimum_stride)
        return false;

    required = (uint64_t)stride_bytes * EXYNOS_HX8279D_HEIGHT;

    /* Reject overflow and ranges that exceed the reserved handover area. */
    if (required / EXYNOS_HX8279D_HEIGHT != stride_bytes)
        return false;
    if (address < EXYNOS7904_FB_HANDOVER_BASE)
        return false;
    if (address - EXYNOS7904_FB_HANDOVER_BASE >
        EXYNOS7904_FB_HANDOVER_SIZE)
        return false;
    if (length > EXYNOS7904_FB_HANDOVER_SIZE -
                 (address - EXYNOS7904_FB_HANDOVER_BASE))
        return false;

    return length >= required;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_MODE_H */
