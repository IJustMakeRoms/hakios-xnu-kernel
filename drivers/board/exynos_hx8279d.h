/*
 * Samsung SM-T510 HX8279D LCD panel profile.
 *
 * Transcribed from:
 * arch/arm64/boot/dts/exynos/dtbo/display-lcd_gta3xl_common.dtsi
 * in gta3xlwifi-dev/android_kernel_gta3xlwifi.
 *
 * Descriptive profile only. GPIO polarity, regulator ownership, DSI host
 * setup, and panel command tables must be implemented and validated before
 * this sequence is executed on hardware.
 */
#ifndef HAKIOS_EXYNOS_HX8279D_H
#define HAKIOS_EXYNOS_HX8279D_H

#define EXYNOS_HX8279D_WIDTH              1200u
#define EXYNOS_HX8279D_HEIGHT             1920u
#define EXYNOS_HX8279D_REFRESH_HZ         60u

/* Horizontal: HBP, HFP, HSW. Vertical: VBP, VFP, VSW. */
#define EXYNOS_HX8279D_HBP                40u
#define EXYNOS_HX8279D_HFP                150u
#define EXYNOS_HX8279D_HSW                10u
#define EXYNOS_HX8279D_VBP                18u
#define EXYNOS_HX8279D_VFP                22u
#define EXYNOS_HX8279D_VSW                4u

/* MIPI-DSI link profile from the vendor panel DTS. */
#define EXYNOS_HX8279D_DSI_LANES          4u
#define EXYNOS_HX8279D_DSI_HS_CLOCK_MHZ   990u
#define EXYNOS_HX8279D_DSI_ESCAPE_MHZ     16u
#define EXYNOS_HX8279D_DSI_PMS_P          4u
#define EXYNOS_HX8279D_DSI_PMS_M          305u
#define EXYNOS_HX8279D_DSI_PMS_S          1u

/* Vendor DTS: video mode, single DSIM, software DECON trigger. */
#define EXYNOS_HX8279D_VIDEO_MODE         0u /* vendor DTS mode=0: video mode */
#define EXYNOS_HX8279D_SINGLE_DSIM        1u
#define EXYNOS_HX8279D_DECON_SW_TRIGGER   1u

/*
 * Vendor panel power-on order:
 *   LDO enable high; wait 10 ms;
 *   buck enable high; wait 15 ms.
 *
 * Panel reset:
 *   reset high; wait 10 ms;
 *   reset low;  wait 10 ms;
 *   reset high; wait 10 ms.
 *
 * GPIO names from DTS: gpio_ldo_en (GPG2.6), gpio_buck_en (GPG2.7),
 * gpio_lcd_rst (GPG1.7). Do not toggle until GPIO/pinctrl and regulator
 * ownership are established.
 */

#endif /* HAKIOS_EXYNOS_HX8279D_H */
