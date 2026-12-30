/*
 * Exynos DSIM0 PLL/escape-clock setup for Samsung SM-T510.
 *
 * Adapted from Samsung vendor dsim_reg_set_clocks(), dsim_reg_set_pll_freq(),
 * dsim_reg_enable_pll(), and regs-dsim.h:
 * gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * IMPORTANT: caller must already own DSIM0 MMIO and have acquired the
 * display power, clock and D-PHY sessions. This routine never resets DSIM.
 * If the bootloader has already stabilised the PLL or requested HS clock,
 * it returns HANDOVER without writing any register.
 */
#ifndef HAKIOS_EXYNOS_DSIM_PLL_H
#define HAKIOS_EXYNOS_DSIM_PLL_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_dsim_transport.h"
#include "exynos_dsim_t510_profile.h"
#include "exynos_dsim_dphy_timing.h"

#define EXYNOS_DSIM_CLK_CTRL       0x0020u
#define EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK (1u << 20)
#define EXYNOS_DSIM_CLK_CTRL_ESCCLK_EN        (1u << 16)
#define EXYNOS_DSIM_CLK_CTRL_ESC_PRESCALER_MASK 0xffu

#define EXYNOS_DSIM_LINK_STATUS3  0x0014u
#define EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE (1u << 0)

#define EXYNOS_DSIM_PLLCTRL       0x00a0u
#define EXYNOS_DSIM_PLLCTRL_PLL_EN (1u << 23)
#define EXYNOS_DSIM_PLLCTRL_PMS_MASK 0x7ffffu
#define EXYNOS_DSIM_PLL_CTRL1     0x00a4u
#define EXYNOS_DSIM_PLL_CTRL2     0x00a8u
#define EXYNOS_DSIM_PLLTMR        0x00acu
#define EXYNOS_DSIM_PHYCTRL_B2    0x00b4u
#define EXYNOS_DSIM_PHYCTRL_M1    0x00c0u
#define EXYNOS_DSIM_PHYCTRL_M2    0x00c4u

#define EXYNOS_DSIM_PLL_STABLE_TIME 0x15f90u
#define EXYNOS_DSIM_PLL_POLL_LIMIT  1000u

enum exynos_dsim_pll_result {
    EXYNOS_DSIM_PLL_CONFIGURED = 0,
    EXYNOS_DSIM_PLL_HANDOVER = 1,
    EXYNOS_DSIM_PLL_BAD_ARGUMENT = -1,
    EXYNOS_DSIM_PLL_BAD_PROFILE = -2,
    EXYNOS_DSIM_PLL_NOT_STABLE = -3
};

struct exynos_dsim_pll_io {
    struct exynos_dsim_io registers;
    void *delay_context;
    void (*delay_us)(void *context, uint32_t microseconds);
};

static inline bool
exynos_dsim_pll_io_valid(const struct exynos_dsim_pll_io *io)
{
    return io && exynos_dsim_io_valid(&io->registers) && io->delay_us;
}

/*
 * Samsung vendor DSIM_PHY_CHARIC_VAL[0], the DSIM0 row:
 * MPLL_CTRL1=0x40000000; MPLL_CTRL2, B_DPHY_CTRL2,
 * M_DPHY_CTRL1 and M_DPHY_CTRL2 are zero.
 */
static inline enum exynos_dsim_pll_result
exynos_t510_dsim_configure_pll(const struct exynos_dsim_pll_io *io)
{
    const struct exynos_dsim_io *regs;
    uint32_t clk_control, link_status, pll_control;
    uint32_t escape_divider, escape_actual;
    uint32_t hs_clock, byte_clock, pms;
    uint32_t i;

    if (!exynos_dsim_pll_io_valid(io))
        return EXYNOS_DSIM_PLL_BAD_ARGUMENT;

    regs = &io->registers;

    /* Preserve the bootloader's live display link without touching it. */
    clk_control = regs->read32(regs->context, EXYNOS_DSIM_CLK_CTRL);
    link_status = regs->read32(regs->context, EXYNOS_DSIM_LINK_STATUS3);
    if ((clk_control & EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK) != 0u ||
        (link_status & EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) != 0u)
        return EXYNOS_DSIM_PLL_HANDOVER;

    if (!exynos_t510_dsim_profile_valid())
        return EXYNOS_DSIM_PLL_BAD_PROFILE;

    hs_clock = (EXYNOS_T510_DSIM_PLL_M *
                EXYNOS_T510_DSIM_REF_CLOCK_MHZ) /
               (EXYNOS_T510_DSIM_PLL_P *
                (1u << EXYNOS_T510_DSIM_PLL_S));
    byte_clock = hs_clock / 8u;

    if (!exynos_t510_dsim_escape_clock(
            byte_clock, EXYNOS_T510_DSIM_ESCAPE_REQUEST_MHZ,
            &escape_divider, &escape_actual) ||
        escape_divider > EXYNOS_DSIM_CLK_CTRL_ESC_PRESCALER_MASK)
        return EXYNOS_DSIM_PLL_BAD_PROFILE;

    /* Recheck the handover state immediately before the first write. */
    clk_control = regs->read32(regs->context, EXYNOS_DSIM_CLK_CTRL);
    link_status = regs->read32(regs->context, EXYNOS_DSIM_LINK_STATUS3);
    if ((clk_control & EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK) != 0u ||
        (link_status & EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) != 0u)
        return EXYNOS_DSIM_PLL_HANDOVER;

    /* Vendor dsim_reg_set_esc_clk_prescaler(id, 1, esc_div). */
    clk_control &= ~(EXYNOS_DSIM_CLK_CTRL_ESCCLK_EN |
                     EXYNOS_DSIM_CLK_CTRL_ESC_PRESCALER_MASK);
    clk_control |= EXYNOS_DSIM_CLK_CTRL_ESCCLK_EN | escape_divider;
    regs->write32(regs->context, EXYNOS_DSIM_CLK_CTRL, clk_control);

    /* DSIM0 analog characteristics from vendor PHY_CHARIC_VAL[0]. */
    regs->write32(regs->context, EXYNOS_DSIM_PLL_CTRL1, 0x40000000u);
    regs->write32(regs->context, EXYNOS_DSIM_PLL_CTRL2, 0x00000000u);
    regs->write32(regs->context, EXYNOS_DSIM_PHYCTRL_B2, 0x00000000u);
    regs->write32(regs->context, EXYNOS_DSIM_PHYCTRL_M1, 0x00000000u);
    regs->write32(regs->context, EXYNOS_DSIM_PHYCTRL_M2, 0x00000000u);

    if (!exynos_t510_dsim_program_dphy_timing(regs))
        return EXYNOS_DSIM_PLL_BAD_PROFILE;

    /* Vendor PMS packing: P[18:13], M[12:3], S[2:0]. */
    pms = ((EXYNOS_T510_DSIM_PLL_P & 0x3fu) << 13) |
          ((EXYNOS_T510_DSIM_PLL_M & 0x3ffu) << 3) |
          (EXYNOS_T510_DSIM_PLL_S & 0x7u);
    pll_control = regs->read32(regs->context, EXYNOS_DSIM_PLLCTRL);
    pll_control = (pll_control & ~EXYNOS_DSIM_PLLCTRL_PMS_MASK) |
                  (pms & EXYNOS_DSIM_PLLCTRL_PMS_MASK);
    regs->write32(regs->context, EXYNOS_DSIM_PLLCTRL, pll_control);

    /* Vendor dsim_reg_pll_stable_time() then PLL_EN. */
    regs->write32(regs->context, EXYNOS_DSIM_PLLTMR,
                  EXYNOS_DSIM_PLL_STABLE_TIME);
    pll_control = regs->read32(regs->context, EXYNOS_DSIM_PLLCTRL);
    regs->write32(regs->context, EXYNOS_DSIM_PLLCTRL,
                  pll_control | EXYNOS_DSIM_PLLCTRL_PLL_EN);

    /* Vendor loop: 1000 x 10us, kept bounded and callback-driven. */
    for (i = 0; i < EXYNOS_DSIM_PLL_POLL_LIMIT; ++i) {
        if ((regs->read32(regs->context, EXYNOS_DSIM_LINK_STATUS3) &
             EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) != 0u)
            return EXYNOS_DSIM_PLL_CONFIGURED;
        io->delay_us(io->delay_context, 10u);
    }

    return EXYNOS_DSIM_PLL_NOT_STABLE;
}

#endif /* HAKIOS_EXYNOS_DSIM_PLL_H */
