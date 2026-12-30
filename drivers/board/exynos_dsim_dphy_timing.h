/*
 * Exynos DSIM D-PHY timing register programming.
 *
 * Directly adapted from Samsung's dsim_reg_set_dphy_timing_values() and
 * regs-dsim.h in gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * This routine writes only the four timing registers. It does not enable
 * clocks/PLL, reset DSIM, change lanes, or access panel GPIOs. The caller
 * must already own and map DSIM0 and hold the required PHY/clock leases.
 */
#ifndef HAKIOS_EXYNOS_DSIM_DPHY_TIMING_H
#define HAKIOS_EXYNOS_DSIM_DPHY_TIMING_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_dsim_transport.h"
#include "exynos_dsim_t510_profile.h"

#define EXYNOS_DSIM_PHYCTRL_B1  0x00b0u
#define EXYNOS_DSIM_PHY_TIMING  0x00d0u
#define EXYNOS_DSIM_PHY_TIMING1 0x00d4u
#define EXYNOS_DSIM_PHY_TIMING2 0x00d8u

#define EXYNOS_DSIM_DPHY_FIELD_MASK 0xffu
#define EXYNOS_DSIM_B_DPHYCTL_MASK  0x3ffu

static inline bool
exynos_dsim_dphy_timing_valid(const struct exynos_dsim_dphy_timing *timing)
{
    return timing &&
           timing->clk_prepare <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->clk_zero <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->clk_post <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->clk_trail <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->hs_prepare <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->hs_zero <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->hs_trail <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->lpx <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->hs_exit <= EXYNOS_DSIM_DPHY_FIELD_MASK &&
           timing->b_dphyctl <= EXYNOS_DSIM_B_DPHYCTL_MASK;
}

/*
 * Vendor register packing:
 * PHY_TIMING  = TLPX[15:8] | THSEXIT[7:0]
 * PHY_TIMING1 = TCLKPREPARE[31:24] | TCLKZERO[23:16] |
 *               TCLKPOST[15:8] | TCLKTRAIL[7:0]
 * PHY_TIMING2 = THSPREPARE[23:16] | THSZERO[15:8] | THSTRAIL[7:0]
 * PHYCTRL_B1 = B_DPHYCTL[9:0]
 */
static inline bool
exynos_dsim_program_dphy_timing(
    const struct exynos_dsim_io *io,
    const struct exynos_dsim_dphy_timing *timing)
{
    uint32_t value;

    if (!exynos_dsim_io_valid(io) ||
        !exynos_dsim_dphy_timing_valid(timing))
        return false;

    value = ((uint32_t)timing->lpx << 8) |
            (uint32_t)timing->hs_exit;
    io->write32(io->context, EXYNOS_DSIM_PHY_TIMING, value);

    value = ((uint32_t)timing->clk_prepare << 24) |
            ((uint32_t)timing->clk_zero << 16) |
            ((uint32_t)timing->clk_post << 8) |
            (uint32_t)timing->clk_trail;
    io->write32(io->context, EXYNOS_DSIM_PHY_TIMING1, value);

    value = ((uint32_t)timing->hs_prepare << 16) |
            ((uint32_t)timing->hs_zero << 8) |
            (uint32_t)timing->hs_trail;
    io->write32(io->context, EXYNOS_DSIM_PHY_TIMING2, value);

    io->write32(io->context, EXYNOS_DSIM_PHYCTRL_B1,
                (uint32_t)timing->b_dphyctl);
    return true;
}

/* Board-specific entry point for the Samsung SM-T510 / HX8279D panel. */
static inline bool
exynos_t510_dsim_program_dphy_timing(const struct exynos_dsim_io *io)
{
    return exynos_dsim_program_dphy_timing(io, &exynos_t510_dphy_timing);
}

#endif /* HAKIOS_EXYNOS_DSIM_DPHY_TIMING_H */
