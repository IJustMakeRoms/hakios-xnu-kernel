/*
 * Exynos DSIM video-mode configuration for SM-T510 / HX8279D.
 *
 * Adapted from Samsung dsim_reg_set_config(), dsim_reg_set_porch(),
 * dsim_reg_set_pixel_format(), and regs-dsim.h:
 * gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * This configures the serial link only. It does not start DECON/DPP scanout.
 * Caller must have acquired DSIM0 MMIO ownership and completed PLL setup.
 */
#ifndef HAKIOS_EXYNOS_DSIM_VIDEO_CONFIG_H
#define HAKIOS_EXYNOS_DSIM_VIDEO_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_dsim_pll.h"

#define EXYNOS_DSIM_TIMEOUT       0x0028u
#define EXYNOS_DSIM_ESCMODE       0x002cu
#define EXYNOS_DSIM_CMD_CONFIG    0x0080u
#define EXYNOS_DSIM_STOP_STATE_COUNT 10u
#define EXYNOS_DSIM_BTA_TIMEOUT   0xffu
#define EXYNOS_DSIM_LP_RX_TIMEOUT 0xffffu
#define EXYNOS_DSIM_STABLE_VFP    2u
#define EXYNOS_DSIM_PH_FIFO_THRESHOLD 32u
#define EXYNOS_DSIM_VPORCH_CMD_ALLOW_SHIFT 24u
#define EXYNOS_DSIM_VPORCH_STABLE_VFP_SHIFT 16u
#define EXYNOS_DSIM_VPORCH_CMD_ALLOW_MASK (0xffu << 24)
#define EXYNOS_DSIM_VPORCH_STABLE_VFP_MASK (0xffu << 16)
#define EXYNOS_DSIM_ESCMODE_STOP_STATE_MASK (0x7ffu << 21)
#define EXYNOS_DSIM_CMD_MULTI_PACKET_MASK 0x3fu
#define EXYNOS_DSIM_CMD_MULTI_PACKET_ENABLE (1u << 8)
#define EXYNOS_DSIM_CMD_PACKET_GO_ENABLE (1u << 16)
#define EXYNOS_DSIM_CMD_PACKET_GO_READY (1u << 17)
#define EXYNOS_DSIM_NUM_OF_TRANSFER 0x0030u
#define EXYNOS_DSIM_THRESHOLD     0x0038u
#define EXYNOS_DSIM_RESOL          0x003cu
#define EXYNOS_DSIM_VPORCH         0x0040u
#define EXYNOS_DSIM_HPORCH         0x0044u
#define EXYNOS_DSIM_SYNC           0x0048u
#define EXYNOS_DSIM_CONFIG_VIDEO   (1u << 18)
#define EXYNOS_DSIM_CONFIG_HFP_DISABLE (1u << 22)
#define EXYNOS_DSIM_CONFIG_HBP_DISABLE (1u << 21)
#define EXYNOS_DSIM_CONFIG_HSA_DISABLE (1u << 20)
#define EXYNOS_DSIM_CONFIG_HSE_DISABLE (1u << 23)
#define EXYNOS_DSIM_CONFIG_SYNC_INFORM (1u << 27)
#define EXYNOS_DSIM_CONFIG_BURST_MODE (1u << 26)
#define EXYNOS_DSIM_CONFIG_NUM_LANES_MASK (3u << 5)
#define EXYNOS_DSIM_CONFIG_PIXEL_FORMAT_MASK (3u << 13)
#define EXYNOS_DSIM_CONFIG_VC_MASK (3u << 15)
#define EXYNOS_DSIM_CONFIG_EOTP (1u << 7)
#define EXYNOS_DSIM_CONFIG_LANES_MASK 0x1fu

enum exynos_dsim_video_config_result {
    EXYNOS_DSIM_VIDEO_CONFIGURED = 0,
    EXYNOS_DSIM_VIDEO_CONFIG_BAD_ARGUMENT = -1,
    EXYNOS_DSIM_VIDEO_CONFIG_PLL_NOT_READY = -2,
    EXYNOS_DSIM_VIDEO_CONFIG_LINK_ACTIVE = -3
};

static inline void
exynos_dsim_write_mask(const struct exynos_dsim_io *io,
                       uint32_t offset, uint32_t value, uint32_t mask)
{
    uint32_t current = io->read32(io->context, offset);
    io->write32(io->context, offset, (current & ~mask) | (value & mask));
}

static inline enum exynos_dsim_video_config_result
exynos_t510_dsim_configure_video(const struct exynos_dsim_io *io)
{
    uint32_t config, clk, status;
    uint32_t vfp_allow, cmd_config, escmode;

    if (!exynos_dsim_io_valid(io))
        return EXYNOS_DSIM_VIDEO_CONFIG_BAD_ARGUMENT;

    clk = io->read32(io->context, EXYNOS_DSIM_CLK_CTRL);
    status = io->read32(io->context, EXYNOS_DSIM_LINK_STATUS3);
    if ((clk & EXYNOS_DSIM_CLK_CTRL_TX_REQUEST_HSCLK) != 0u)
        return EXYNOS_DSIM_VIDEO_CONFIG_LINK_ACTIVE;
    if ((status & EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) == 0u)
        return EXYNOS_DSIM_VIDEO_CONFIG_PLL_NOT_READY;

    /*
     * Vendor video mode: RGB24 (format value 0), VC0, four data lanes,
     * burst mode, HFP disabled, HSA/HBP/HSE enabled, DSC disabled.
     * EoTP remains enabled, matching the vendor default unless the panel
     * profile later establishes that the DDI explicitly disables it.
     */
    config = io->read32(io->context, EXYNOS_DSIM_CONFIG);
    config &= ~(EXYNOS_DSIM_CONFIG_NUM_LANES_MASK |
                EXYNOS_DSIM_CONFIG_PIXEL_FORMAT_MASK |
                EXYNOS_DSIM_CONFIG_VC_MASK |
                EXYNOS_DSIM_CONFIG_VIDEO |
                EXYNOS_DSIM_CONFIG_HFP_DISABLE |
                EXYNOS_DSIM_CONFIG_HBP_DISABLE |
                EXYNOS_DSIM_CONFIG_HSA_DISABLE |
                EXYNOS_DSIM_CONFIG_HSE_DISABLE |
                EXYNOS_DSIM_CONFIG_SYNC_INFORM |
                EXYNOS_DSIM_CONFIG_BURST_MODE |
                EXYNOS_DSIM_CONFIG_LANES_MASK);
    config |= (3u << 5) | EXYNOS_DSIM_CONFIG_VIDEO |
              EXYNOS_DSIM_CONFIG_HFP_DISABLE |
              EXYNOS_DSIM_CONFIG_BURST_MODE |
              EXYNOS_DSIM_CONFIG_EOTP | 0x1fu;
    io->write32(io->context, EXYNOS_DSIM_CONFIG, config);

    /* Vendor DSIM_RESOL and porch/sync register layout. */
    io->write32(io->context, EXYNOS_DSIM_THRESHOLD,
                EXYNOS_T510_PANEL_WIDTH);
    io->write32(io->context, EXYNOS_DSIM_RESOL,
                (EXYNOS_T510_PANEL_HEIGHT << 16) |
                EXYNOS_T510_PANEL_WIDTH);

    /*
     * Exact Samsung vendor video-mode values:
     * STABLE_VFP=2, CMD_ALLOW=VFP-2-3, stop-state count=0xA,
     * BTA timeout=0xFF, LP receive timeout=0xFFFF.
     */
    vfp_allow = (EXYNOS_T510_VFP << 8) | EXYNOS_T510_VBP |
                (EXYNOS_DSIM_STABLE_VFP <<
                 EXYNOS_DSIM_VPORCH_STABLE_VFP_SHIFT) |
                ((EXYNOS_T510_VFP - EXYNOS_DSIM_STABLE_VFP - 3u) <<
                 EXYNOS_DSIM_VPORCH_CMD_ALLOW_SHIFT);
    io->write32(io->context, EXYNOS_DSIM_VPORCH, vfp_allow);

    io->write32(io->context, EXYNOS_DSIM_TIMEOUT,
                (EXYNOS_DSIM_BTA_TIMEOUT << 16) |
                EXYNOS_DSIM_LP_RX_TIMEOUT);
    escmode = io->read32(io->context, EXYNOS_DSIM_ESCMODE);
    escmode = (escmode & ~EXYNOS_DSIM_ESCMODE_STOP_STATE_MASK) |
              (EXYNOS_DSIM_STOP_STATE_COUNT << 21);
    io->write32(io->context, EXYNOS_DSIM_ESCMODE, escmode);

    cmd_config = io->read32(io->context, EXYNOS_DSIM_CMD_CONFIG);
    cmd_config &= ~(EXYNOS_DSIM_CMD_MULTI_PACKET_MASK |
                    EXYNOS_DSIM_CMD_MULTI_PACKET_ENABLE |
                    EXYNOS_DSIM_CMD_PACKET_GO_ENABLE |
                    EXYNOS_DSIM_CMD_PACKET_GO_READY);
    cmd_config |= EXYNOS_DSIM_PH_FIFO_THRESHOLD;
    io->write32(io->context, EXYNOS_DSIM_CMD_CONFIG, cmd_config);
    io->write32(io->context, EXYNOS_DSIM_HPORCH,
                (EXYNOS_T510_HFP << 16) | EXYNOS_T510_HBP);
    io->write32(io->context, EXYNOS_DSIM_SYNC,
                (EXYNOS_T510_VSW << 16) | EXYNOS_T510_HSW);

    /* Vendor formula: xres * yres / threshold; threshold equals xres. */
    io->write32(io->context, EXYNOS_DSIM_NUM_OF_TRANSFER,
                (EXYNOS_T510_PANEL_WIDTH * EXYNOS_T510_PANEL_HEIGHT) /
                EXYNOS_T510_PANEL_WIDTH);

    return EXYNOS_DSIM_VIDEO_CONFIGURED;
}

#endif /* HAKIOS_EXYNOS_DSIM_VIDEO_CONFIG_H */
