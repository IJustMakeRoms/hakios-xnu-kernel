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
#define EXYNOS_T510_DSIM_HS_CLOCK_MHZ      991u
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
 * Port of the vendor dsim_reg_get_dphy_timing() selection for this board.
 * PMS arithmetic yields 991 MHz (integer MHz); the vendor table index is
 * (1500 - 991) / 10 = 50, selecting its 1000 MHz row. The 990 MHz row has
 * identical timing fields. The 123 MHz byte clock and requested 16 MHz
 * escape clock resolve to divider 8 / actual 15 MHz; b_dphyctl[8] = 0x177.
 */
static const struct exynos_dsim_dphy_timing exynos_t510_dphy_timing = {
    1000u, 8u, 43u, 13u, 9u, 9u, 15u, 12u, 7u, 12u, 0x177u
};

/* Exact bounded equivalent of the vendor escape-clock divider arithmetic. */
static inline bool
exynos_t510_dsim_escape_clock(uint32_t byte_clock_mhz,
                             uint32_t requested_mhz,
                             uint32_t *divider,
                             uint32_t *actual_mhz)
{
    uint32_t div;

    if (!divider || !actual_mhz || requested_mhz == 0u ||
        byte_clock_mhz < requested_mhz)
        return false;

    div = byte_clock_mhz / requested_mhz;
    if (div == 0u)
        return false;
    if ((byte_clock_mhz / div) > requested_mhz)
        ++div;
    if (div == 0u)
        return false;

    *divider = div;
    *actual_mhz = byte_clock_mhz / div;
    return *actual_mhz >= 7u && *actual_mhz <= 20u;
}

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
           hs_clock == EXYNOS_T510_DSIM_HS_CLOCK_MHZ &&
           exynos_t510_dphy_timing.hs_clock_mhz == 1000u;
}

#endif /* HAKIOS_EXYNOS_DSIM_T510_PROFILE_H */
