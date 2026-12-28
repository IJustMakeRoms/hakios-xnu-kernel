#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_display_preflight.h"

static void valid_resources_pass(void)
{
    const struct exynos_display_region regions[] = {
        { EXYNOS7904_DECON_F_BASE, EXYNOS7904_DECON_F_SIZE },
        { EXYNOS7904_DSIM0_BASE, EXYNOS7904_DSIM0_SIZE },
        { EXYNOS7904_DPP0_BASE, EXYNOS7904_DPP0_SIZE },
        { EXYNOS7904_IDMA_G0_BASE, EXYNOS7904_IDMA_G0_SIZE },
        { EXYNOS7904_DPU_DMA_BASE, EXYNOS7904_DPU_DMA_SIZE },
        { EXYNOS7904_MIPI_DPHY_BASE, 0x1000u }
    };
    const uint32_t stride = EXYNOS_HX8279D_WIDTH * 4u;
    const uint64_t bytes = (uint64_t)stride * EXYNOS_HX8279D_HEIGHT;
    assert(exynos_display_preflight(regions,
        sizeof(regions) / sizeof(regions[0]),
        EXYNOS7904_FB_HANDOVER_BASE, bytes, stride) ==
        EXYNOS_DISPLAY_PREFLIGHT_OK);
}

static void overlap_is_rejected(void)
{
    const struct exynos_display_region regions[] = {
        { 0x1000u, 0x100u }, { 0x1080u, 0x100u }
    };
    assert(exynos_display_preflight(regions, 2,
        EXYNOS7904_FB_HANDOVER_BASE, 0, 0) ==
        EXYNOS_DISPLAY_PREFLIGHT_OVERLAP);
}

static void overflow_and_empty_regions_are_rejected(void)
{
    const struct exynos_display_region overflow[] = {
        { UINT64_MAX - 7u, 16u }
    };
    const struct exynos_display_region empty[] = {
        { 0x1000u, 0u }
    };
    assert(exynos_display_preflight(overflow, 1, 0, 0, 0) ==
        EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION);
    assert(exynos_display_preflight(empty, 1, 0, 0, 0) ==
        EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION);
    assert(exynos_display_preflight(NULL, 0, 0, 0, 0) ==
        EXYNOS_DISPLAY_PREFLIGHT_BAD_REGION);
}

static void invalid_framebuffer_is_rejected(void)
{
    const struct exynos_display_region regions[] = {
        { EXYNOS7904_DECON_F_BASE, EXYNOS7904_DECON_F_SIZE }
    };
    const uint32_t stride = EXYNOS_HX8279D_WIDTH * 4u;
    const uint64_t bytes = (uint64_t)stride * EXYNOS_HX8279D_HEIGHT;
    assert(exynos_display_preflight(regions, 1,
        EXYNOS7904_FB_HANDOVER_BASE, bytes - 1u, stride) ==
        EXYNOS_DISPLAY_PREFLIGHT_BAD_FRAMEBUFFER);
    assert(exynos_display_preflight(regions, 1,
        EXYNOS7904_FB_HANDOVER_BASE, bytes, stride - 1u) ==
        EXYNOS_DISPLAY_PREFLIGHT_BAD_FRAMEBUFFER);
}

int main(void)
{
    valid_resources_pass();
    overlap_is_rejected();
    overflow_and_empty_regions_are_rejected();
    invalid_framebuffer_is_rejected();
    puts("SM-T510 display preflight: 4 scenarios passed");
    return 0;
}
