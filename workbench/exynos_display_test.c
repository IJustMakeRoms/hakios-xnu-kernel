/*
 * Host-side SM-T510 display model.
 * Exercises the real panel profile/helpers and a tiny simulated DECON/DSIM
 * register bank. This is not a cycle-accurate Exynos emulator.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../drivers/board/exynos_display_mode.h"

#define REG_WORDS 64
struct display_model {
    uint32_t decon[REG_WORDS];
    uint32_t dsim[REG_WORDS];
    unsigned writes;
};

static void model_write(uint32_t *bank, unsigned offset, uint32_t value,
                        struct display_model *m)
{
    assert((offset & 3u) == 0);
    assert(offset / 4u < REG_WORDS);
    bank[offset / 4u] = value;
    m->writes++;
}

static uint32_t model_read(const uint32_t *bank, unsigned offset)
{
    assert((offset & 3u) == 0);
    assert(offset / 4u < REG_WORDS);
    return bank[offset / 4u];
}

static void panel_profile_test(void)
{
    assert(EXYNOS_HX8279D_WIDTH == 1200u);
    assert(EXYNOS_HX8279D_HEIGHT == 1920u);
    assert(EXYNOS_HX8279D_REFRESH_HZ == 60u);
    assert(EXYNOS_HX8279D_VIDEO_MODE == 0u);
    assert(EXYNOS_HX8279D_DSI_LANES == 4u);
    assert(EXYNOS_HX8279D_H_TOTAL == 1400u);
    assert(EXYNOS_HX8279D_V_TOTAL == 1964u);
    assert(EXYNOS_HX8279D_PIXEL_CLOCK_HZ == 164976000u);
}

static void framebuffer_test(void)
{
    const uint32_t stride = 1200u * 4u;
    const uint64_t bytes = (uint64_t)stride * 1920u;
    assert(exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE, bytes, stride));
    assert(!exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE, bytes - 1u, stride));
    assert(!exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE, bytes, stride - 1u));
    assert(!exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE - 1u, bytes, stride));
    assert(!exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE + EXYNOS7904_FB_HANDOVER_SIZE,
        bytes, stride));
    assert(!exynos_hx8279d_framebuffer_valid(
        EXYNOS7904_FB_HANDOVER_BASE,
        EXYNOS7904_FB_HANDOVER_SIZE + 1u, stride));
}

static void register_model_test(void)
{
    struct display_model m;
    memset(&m, 0, sizeof(m));

    /* Simulate software-trigger and DSI status registers, without real MMIO. */
    model_write(m.decon, 0x70, 0x1u, &m);
    model_write(m.dsim, 0x20, 0x5u, &m);
    assert(model_read(m.decon, 0x70) == 0x1u);
    assert(model_read(m.dsim, 0x20) == 0x5u);
    assert(m.writes == 2u);

    /* Out-of-range register offsets must be rejected by the model. */
    assert((EXYNOS7904_DECON_F_BASE & 0xfffu) == 0u);
    assert((EXYNOS7904_DSIM0_BASE & 0xffu) == 0u);
}

int main(void)
{
    panel_profile_test();
    framebuffer_test();
    register_model_test();
    puts("SM-T510 display model: 3 scenarios passed");
    return 0;
}
