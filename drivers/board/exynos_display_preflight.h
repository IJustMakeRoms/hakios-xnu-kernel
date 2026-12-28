/*
 * Safe preflight checks for the SM-T510 Exynos display path.
 *
 * This validates the described resources only. It does not map MMIO, enable
 * clocks, change power domains, reset the panel, or start scanout.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_PREFLIGHT_H
#define HAKIOS_EXYNOS_DISPLAY_PREFLIGHT_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_mode.h"

struct exynos_display_region {
    uint64_t base;
    uint64_t size;
};

enum exynos_display_preflight_error {
    EXYNOS_DISPLAY_PREFLIGHT_OK = 0,
    EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION,
    EXYNOS_DISPLAY_PREFLIGHT_OVERLAP,
    EXYNOS_DISPLAY_PREFLIGHT_BAD_PANEL_PROFILE,
    EXYNOS_DISPLAY_PREFLIGHT_BAD_FRAMEBUFFER
};

static inline bool
exynos_display_region_valid(struct exynos_display_region region)
{
    return region.size != 0 && region.base <= UINT64_MAX - region.size;
}

static inline bool
exynos_display_regions_overlap(struct exynos_display_region a,
                               struct exynos_display_region b)
{
    if (!exynos_display_region_valid(a) ||
        !exynos_display_region_valid(b))
        return false;
    return a.base < b.base + b.size && b.base < a.base + a.size;
}

static inline enum exynos_display_preflight_error
exynos_display_preflight(const struct exynos_display_region *regions,
                         unsigned count, uint64_t framebuffer,
                         uint64_t framebuffer_length, uint32_t stride)
{
    unsigned i, j;
    const uint64_t minimum_clock =
        (uint64_t)EXYNOS_HX8279D_H_TOTAL *
        (uint64_t)EXYNOS_HX8279D_V_TOTAL *
        (uint64_t)EXYNOS_HX8279D_REFRESH_HZ;

    if (!regions || count == 0)
        return EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION;

    for (i = 0; i < count; ++i) {
        if (!exynos_display_region_valid(regions[i]))
            return EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION;
        for (j = i + 1; j < count; ++j) {
            if (!exynos_display_region_valid(regions[j]))
                return EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION;
            if (exynos_display_regions_overlap(regions[i], regions[j]))
                return EXYNOS_DISPLAY_PREFLIGHT_OVERLAP;
        }
    }

    if (EXYNOS_HX8279D_WIDTH != EXYNOS7904_PANEL_WIDTH ||
        EXYNOS_HX8279D_HEIGHT != EXYNOS7904_PANEL_HEIGHT ||
        EXYNOS_HX8279D_DSI_LANES != 4u ||
        EXYNOS_HX8279D_VIDEO_MODE != 0u ||
        minimum_clock != EXYNOS_HX8279D_PIXEL_CLOCK_HZ)
        return EXYNOS_DISPLAY_PREFLIGHT_BAD_PANEL_PROFILE;

    if (!exynos_hx8279d_framebuffer_valid(framebuffer,
                                           framebuffer_length, stride))
        return EXYNOS_DISPLAY_PREFLIGHT_BAD_FRAMEBUFFER;

    return EXYNOS_DISPLAY_PREFLIGHT_OK;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_PREFLIGHT_H */
