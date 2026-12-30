/*
 * Exynos DSIM lane and HS-clock startup for Samsung SM-T510.
 *
 * Adapted from Samsung vendor dsim_reg_set_lanes(), dsim_reg_set_hs_clock(),
 * dsim_reg_wait_hs_clk_ready(), and regs-dsim.h:
 * gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * Caller must own DSIM0 MMIO and have valid power, clock and D-PHY leases.
 * This does not reset the controller, alter the panel GPIOs, or enable DECON.
 */
#ifndef HAKIOS_EXYNOS_DSIM_LANE_START_H
#define HAKIOS_EXYNOS_DSIM_LANE_START_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_dsim_transport.h"
#include "exynos_dsim_t510_profile.h"
#include "exynos_dsim_pll.h"

#define EXYNOS_DSIM_CONFIG             0x004cu
#define EXYNOS_DSIM_CONFIG_LANE_COUNT_MASK (0x3u << 5)
#define EXYNOS_DSIM_CONFIG_LANES_ENABLE_MASK 0x1fu
#define EXYNOS_DSIM_LINK_STATUS2        0x0010u
#define EXYNOS_DSIM_LINK_STATUS2_CLK_LANE_MASK (0x3u << 4)
#define EXYNOS_DSIM_DPHY_STATUS         0x001cu
#define EXYNOS_DSIM_DPHY_STATUS_TX_READY_HS_CLK (1u << 10)
#define EXYNOS_DSIM_CLK_CTRL_NONCONT_CLOCK_LANE (1u << 25)
#define EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK (1u << 20)

#define EXYNOS_DSIM_LANE_SETTLE_US 400u
#define EXYNOS_DSIM_HS_POLL_LIMIT  1000u
#define EXYNOS_DSIM_HS_POLL_DELAY_US 10u

enum exynos_dsim_lane_result {
    EXYNOS_DSIM_LANES_STARTED = 0,
    EXYNOS_DSIM_LANES_HANDOVER = 1,
    EXYNOS_DSIM_LANES_BAD_ARGUMENT = -1,
    EXYNOS_DSIM_LANES_PLL_NOT_READY = -2,
    EXYNOS_DSIM_LANES_NOT_READY = -3
};

static inline enum exynos_dsim_lane_result
exynos_t510_dsim_start_lanes(const struct exynos_dsim_pll_io *io)
{
    const struct exynos_dsim_io *regs;
    uint32_t clk, pll_status, config, dphy_status;
    uint32_t i;

    if (!exynos_dsim_pll_io_valid(io))
        return EXYNOS_DSIM_LANES_BAD_ARGUMENT;

    regs = &io->registers;

    /* Never take over a live bootloader display link. */
    clk = regs->read32(regs->context, EXYNOS_DSIM_CLK_CTRL);
    pll_status = regs->read32(regs->context, EXYNOS_DSIM_LINK_STATUS3);
    if ((clk & EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK) != 0u)
        return EXYNOS_DSIM_LANES_HANDOVER;

    /* The PLL routine has just enabled and locked this controller's PLL. */
    if ((pll_status & EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) == 0u)
        return EXYNOS_DSIM_LANES_PLL_NOT_READY;

    /*
     * Vendor lane count field encodes lane_count - 1.
     * Four data lanes => 3; lane-enable bits 0..4 enable CLK + D0..D3.
     */
    config = regs->read32(regs->context, EXYNOS_DSIM_CONFIG);
    config &= ~(EXYNOS_DSIM_CONFIG_LANE_COUNT_MASK |
                EXYNOS_DSIM_CONFIG_LANES_ENABLE_MASK);
    config |= (3u << 5) | 0x1fu;
    regs->write32(regs->context, EXYNOS_DSIM_CONFIG, config);

    io->delay_us(io->delay_context, EXYNOS_DSIM_LANE_SETTLE_US);

    /* Vendor dsim_reg_set_hs_clock(id, 1). */
    clk = regs->read32(regs->context, EXYNOS_DSIM_CLK_CTRL);
    if ((clk & EXYNOS_DSIM_CLK_CTRL_NONCONT_CLOCK_LANE) == 0u) {
        regs->write32(regs->context, EXYNOS_DSIM_CLK_CTRL,
                      clk | EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK);

        for (i = 0; i < EXYNOS_DSIM_HS_POLL_LIMIT; ++i) {
            dphy_status = regs->read32(regs->context,
                                       EXYNOS_DSIM_DPHY_STATUS);
            if ((dphy_status &
                 EXYNOS_DSIM_DPHY_STATUS_TX_READY_HS_CLK) != 0u)
                return EXYNOS_DSIM_LANES_STARTED;
            io->delay_us(io->delay_context,
                         EXYNOS_DSIM_HS_POLL_DELAY_US);
        }
        return EXYNOS_DSIM_LANES_NOT_READY;
    }

    /* Non-continuous clock mode does not wait for TX_READY in vendor code. */
    regs->write32(regs->context, EXYNOS_DSIM_CLK_CTRL,
                  clk | EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK);
    return EXYNOS_DSIM_LANES_STARTED;
}

#endif /* HAKIOS_EXYNOS_DSIM_LANE_START_H */
