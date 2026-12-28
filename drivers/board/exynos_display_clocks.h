/*
 * Exynos 7885 display clock dependencies for the SM-T510.
 *
 * Clock IDs and parent relationships come from the vendor clock binding and
 * clk-exynos7885.c. These are clock-provider IDs, not MMIO register offsets.
 * The header does not request, enable, or retune any clock.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_CLOCKS_H
#define HAKIOS_EXYNOS_DISPLAY_CLOCKS_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS7904_CLOCK_CONTROLLER_BASE  0x12060000u

#define EXYNOS7885_CLK_DISPAUD_BASE       200u
#define EXYNOS7885_CLK_DPU_DPP            (EXYNOS7885_CLK_DISPAUD_BASE + 8u)
#define EXYNOS7885_CLK_DPU_DMA            (EXYNOS7885_CLK_DISPAUD_BASE + 9u)
#define EXYNOS7885_CLK_DPU_DECON0         (EXYNOS7885_CLK_DISPAUD_BASE + 10u)
#define EXYNOS7885_CLK_SMMU_DPU           (EXYNOS7885_CLK_DISPAUD_BASE + 12u)
#define EXYNOS7885_CLK_DISPAUD_BUS        (EXYNOS7885_CLK_DISPAUD_BASE + 18u)

/* Logical readiness bits, deliberately separate from provider clock IDs. */
#define EXYNOS_DISPLAY_CLK_BUS_READY      (1u << 0)
#define EXYNOS_DISPLAY_CLK_SMMU_READY     (1u << 1)
#define EXYNOS_DISPLAY_CLK_DPP_READY      (1u << 2)
#define EXYNOS_DISPLAY_CLK_DMA_READY      (1u << 3)
#define EXYNOS_DISPLAY_CLK_DECON_READY    (1u << 4)

#define EXYNOS_DISPLAY_CLK_REQUIRED       \
    (EXYNOS_DISPLAY_CLK_BUS_READY | EXYNOS_DISPLAY_CLK_SMMU_READY | \
     EXYNOS_DISPLAY_CLK_DPP_READY | EXYNOS_DISPLAY_CLK_DMA_READY | \
     EXYNOS_DISPLAY_CLK_DECON_READY)

#define EXYNOS_DISPLAY_CLK_KNOWN_MASK     EXYNOS_DISPLAY_CLK_REQUIRED

/*
 * Child gates are driven from UMUX_CLKCMU_DISPAUD_BUS in the vendor clock
 * table. DPP/DMA access framebuffer memory through the DPU SMMU, so do not
 * mark either DMA path ready without both the bus and SMMU clocks.
 */
static inline bool
exynos_display_clock_dependencies_valid(uint32_t ready)
{
    if ((ready & ~EXYNOS_DISPLAY_CLK_KNOWN_MASK) != 0)
        return false;
    if ((ready & EXYNOS_DISPLAY_CLK_BUS_READY) == 0 &&
        (ready & ~EXYNOS_DISPLAY_CLK_BUS_READY) != 0)
        return false;
    if ((ready & (EXYNOS_DISPLAY_CLK_DPP_READY |
                  EXYNOS_DISPLAY_CLK_DMA_READY)) != 0 &&
        (ready & EXYNOS_DISPLAY_CLK_SMMU_READY) == 0)
        return false;
    return true;
}

static inline bool
exynos_display_clocks_ready(uint32_t ready)
{
    return exynos_display_clock_dependencies_valid(ready) &&
           (ready & EXYNOS_DISPLAY_CLK_REQUIRED) ==
            EXYNOS_DISPLAY_CLK_REQUIRED;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_CLOCKS_H */
