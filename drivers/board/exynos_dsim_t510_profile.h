/*
 * Samsung SM-T510 / gta3xlwifi HX8279D DSIM profile.
 *
 * Ported from the Samsung vendor kernel:
 *   arch/arm64/boot/dts/exynos/dtbo/display-lcd_gta3xl_common.dtsi
 *   drivers/video/fbdev/exynos/dpu_7885/dsim_reg.c
 *
 * Copyright (C) Samsung Electronics Co., Ltd.
 * This file is distributed under GPL-2.0, consistent with the source driver.
 *
 * This is board configuration data only. It deliberately does not reset,
 * enable, retune, or otherwise modify a DSIM/PHY that may be active from
 * the bootloader. A future hardware driver must first take ownership and
 * preserve the vendor driver's already-running-link handover behaviour.
 */
#ifndef HAKIOS_EXYNOS_DSIM_T510_PROFILE_H
#define HAKIOS_EXYNOS_DSIM_T510_PROFILE_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS_T510_DSIM_LANES             4u
#define EXYNOS_T510_DSIM_HS_CLOCK_MHZ      990u
#define EXYNOS_T510_DSIM_ESCAPE_REQUEST_MHZ 16u
#define EXYNOS_T510_DSIM_REF_CLOCK_MHZ     26u

#define EXYNOS_T510_DSIM_PLL_P             4u
#define EXYNOS_T510_DSIM_PLL_M             305u
#define EXYNOS_T510_DSIM_PLL_S             1u

#define EXYNOS_T510_PANEL_WIDTH            1200u
#define EXYNOS_T510_PANEL_HEIGHT           1920u
#define EXYNOS_T510_PANEL_REFRESH_HZ       60u
#define EXYNOS_T510_PANEL_VIDEO_MODE       1u
#define EXYNOS_T510_PANEL_RGB888           1u

#define EXYNOS_T510_HBP                    40u
#define EXYNOS_T510_HFP                    150u
#define EXYNOS_T510_HSW                    10u
#define EXYNOS_T510_VBP                    18u
#define EXYNOS_T510_VFP                    22u
#define EXYNOS_T510_VSW                    4u

struct exynos_dsim_dphy_timing {
    uint16_t hs_clock_mhz;
    uint8_t clk_prepare;
    uint8_t clk_zero;
    uint8_t clk_post;
    uint8_t clk_trail;
    uint8_t hs_prepare;
    uint8_t hs_zero;
    uint8_t hs_trail;
    uint8_t lpx;
    uint8_t hs_exit;
    uint16_t b_dphyctl;
};

/*
 * Vendor dphy_timing[] entry for 990 MHz:
 * {990, 8, 43, 13, 9, 9, 15, 12, 7, 12}.
 * Vendor escape-clock divider resolves 123 MHz byte clock and 16 MHz
 * request to 15 MHz; b_dphyctl[15 - 7] is 0x177.
 */
static const struct exynos_dsim_dphy_timing exynos_t510_dphy_timing = {
    990u, 8u, 43u, 13u, 9u, 9u, 15u, 12u, 7u, 12u, 0x177u
};

static inline bool
exynos_t510_dsim_profile_valid(void)
{
    uint32_t hs_clock =
        (EXYNOS_T510_DSIM_PLL_M * EXYNOS_T510_DSIM_REF_CLOCK_MHZ) /
        (EXYNOS_T510_DSIM_PLL_P * (1u << EXYNOS_T510_DSIM_PLL_S));

    return EXYNOS_T510_DSIM_LANES == 4u &&
           EXYNOS_T510_PANEL_WIDTH == 1200u &&
           EXYNOS_T510_PANEL_HEIGHT == 1920u &&
           EXYNOS_T510_PANEL_VIDEO_MODE == 1u &&
           hs_clock >= 990u && hs_clock <= 1000u &&
           exynos_t510_dphy_timing.hs_clock_mhz == 990u;
}

#endif /* HAKIOS_EXYNOS_DSIM_T510_PROFILE_H */
