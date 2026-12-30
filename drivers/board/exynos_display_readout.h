/*
 * Read-only SM-T510 display status snapshot.
 *
 * Register offsets and status bits are transcribed from the vendor
 * Exynos7885 DECON/DSIM register headers. Only read32 is provided: this
 * interface cannot issue a register write, clear an interrupt or reset a
 * controller. The caller must establish MMIO mapping and register ownership
 * and hold active power/clock/PHY leases before taking a snapshot.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_READOUT_H
#define HAKIOS_EXYNOS_DISPLAY_READOUT_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_hw.h"
#include "exynos_display_power_provider.h"
#include "exynos_display_clock_provider.h"
#include "exynos_dphy_provider.h"

#define EXYNOS_DECON_GLOBAL_CONTROL_OFFSET       0x0000u
#define EXYNOS_DECON_GLOBAL_CONTROL_IDLE_STATUS  (1u << 5)
#define EXYNOS_DECON_GLOBAL_CONTROL_RUN_STATUS   (1u << 4)
#define EXYNOS_DECON_GLOBAL_CONTROL_DECON_EN     (1u << 1)

#define EXYNOS_DSIM_LINK_STATUS0_OFFSET          0x0008u
#define EXYNOS_DSIM_LINK_STATUS0_VIDEO_ACTIVE    (1u << 24)
#define EXYNOS_DSIM_LINK_STATUS0_LINE_MASK       0x1FFFu
#define EXYNOS_DSIM_LINK_STATUS2_OFFSET          0x0010u
#define EXYNOS_DSIM_LINK_STATUS2_CLK_LANE_MASK   (0x3u << 4)
#define EXYNOS_DSIM_LINK_STATUS3_OFFSET          0x0014u
#define EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE      (1u << 0)
#define EXYNOS_DSIM_DPHY_STATUS_OFFSET           0x001Cu
#define EXYNOS_DSIM_DPHY_TX_READY_HS_CLK         (1u << 10)
#define EXYNOS_DSIM_DPHY_ULPS_CLK                (1u << 9)
#define EXYNOS_DSIM_DPHY_STOP_STATE_CLK          (1u << 8)
#define EXYNOS_DSIM_DPHY_ULPS_DATA_MASK          (0xFu << 4)
#define EXYNOS_DSIM_DPHY_STOP_STATE_DATA_MASK    0xFu

#define EXYNOS_DPHY_ISOLATION_BYPASS_OFFSET      0x0678u

#define EXYNOS_DISPLAY_READOUT_OK                0
#define EXYNOS_DISPLAY_READOUT_BAD_ARGUMENT     -1
#define EXYNOS_DISPLAY_READOUT_NOT_READY        -2
#define EXYNOS_DISPLAY_READOUT_READ_FAILED     -3

struct exynos_display_readout_io {
    void *context;
    bool (*read32)(void *context, uint64_t address, uint32_t *value);
};

struct exynos_display_readout_authority {
    bool register_ownership_confirmed;
    bool mmio_mapped;
    const struct exynos_display_power_session *power;
    const struct exynos_display_clock_session *clocks;
    const struct exynos_dphy_session *dphy;
};

struct exynos_display_readout_snapshot {
    uint32_t decon_global_control;
    uint32_t dsim_link_status0;
    uint32_t dsim_link_status2;
    uint32_t dsim_link_status3;
    uint32_t dsim_dphy_status;
    uint32_t dphy_isolation;

    bool decon_running;
    bool decon_idle;
    bool decon_enabled;
    bool dsim_video_active;
    bool dsim_pll_stable;
    bool dphy_tx_ready_hs_clock;
    bool dphy_clock_stop_state;
    bool dphy_clock_ulps;
    bool dphy_isolation_bypassed;
    uint32_t dsim_current_line;
    uint32_t dsim_clock_lane_state;
    uint32_t dphy_data_stop_state;
    uint32_t dphy_data_ulps_state;
};

static inline bool
exynos_display_readout_authority_ready(
    const struct exynos_display_readout_authority *authority)
{
    return authority &&
           authority->register_ownership_confirmed &&
           authority->mmio_mapped &&
           exynos_display_power_session_ready(authority->power) &&
           exynos_display_clock_session_ready(authority->clocks) &&
           exynos_dphy_session_ready(authority->dphy);
}

static inline bool
exynos_display_readout_read(
    const struct exynos_display_readout_io *io,
    uint64_t base, uint32_t offset, uint32_t *value)
{
    if (!io || !io->read32 || !value ||
        base > UINT64_MAX - (uint64_t)offset)
        return false;

    return io->read32(io->context, base + offset, value);
}

/*
 * The four-lane panel can accept LP command traffic only when the PLL is
 * stable and every data lane plus the clock lane is out of ULPS and in
 * stop-state. This is a status predicate, not a link initialiser.
 */
static inline bool
exynos_display_dsim_lp_command_ready(
    const struct exynos_display_readout_snapshot *snapshot)
{
    return snapshot &&
           snapshot->dsim_pll_stable &&
           snapshot->dphy_clock_stop_state &&
           !snapshot->dphy_clock_ulps &&
           snapshot->dphy_data_stop_state == 0x0fu &&
           snapshot->dphy_data_ulps_state == 0u;
}

static inline int
exynos_display_readout_take(
    const struct exynos_display_readout_io *io,
    const struct exynos_display_readout_authority *authority,
    struct exynos_display_readout_snapshot *snapshot)
{
    struct exynos_display_readout_snapshot out = { 0 };

    if (!io || !io->read32 || !authority || !snapshot)
        return EXYNOS_DISPLAY_READOUT_BAD_ARGUMENT;

    if (!exynos_display_readout_authority_ready(authority))
        return EXYNOS_DISPLAY_READOUT_NOT_READY;

    if (!exynos_display_readout_read(io, EXYNOS7904_DECON_F_BASE,
            EXYNOS_DECON_GLOBAL_CONTROL_OFFSET,
            &out.decon_global_control) ||
        !exynos_display_readout_read(io, EXYNOS7904_DSIM0_BASE,
            EXYNOS_DSIM_LINK_STATUS0_OFFSET,
            &out.dsim_link_status0) ||
        !exynos_display_readout_read(io, EXYNOS7904_DSIM0_BASE,
            EXYNOS_DSIM_LINK_STATUS2_OFFSET,
            &out.dsim_link_status2) ||
        !exynos_display_readout_read(io, EXYNOS7904_DSIM0_BASE,
            EXYNOS_DSIM_LINK_STATUS3_OFFSET,
            &out.dsim_link_status3) ||
        !exynos_display_readout_read(io, EXYNOS7904_DSIM0_BASE,
            EXYNOS_DSIM_DPHY_STATUS_OFFSET,
            &out.dsim_dphy_status) ||
        !exynos_display_readout_read(io, EXYNOS7904_MIPI_DPHY_BASE,
            EXYNOS_DPHY_ISOLATION_BYPASS_OFFSET,
            &out.dphy_isolation))
        return EXYNOS_DISPLAY_READOUT_READ_FAILED;

    out.decon_running =
        (out.decon_global_control & EXYNOS_DECON_GLOBAL_CONTROL_RUN_STATUS) != 0;
    out.decon_idle =
        (out.decon_global_control & EXYNOS_DECON_GLOBAL_CONTROL_IDLE_STATUS) != 0;
    out.decon_enabled =
        (out.decon_global_control & EXYNOS_DECON_GLOBAL_CONTROL_DECON_EN) != 0;
    out.dsim_video_active =
        (out.dsim_link_status0 & EXYNOS_DSIM_LINK_STATUS0_VIDEO_ACTIVE) != 0;
    out.dsim_current_line =
        out.dsim_link_status0 & EXYNOS_DSIM_LINK_STATUS0_LINE_MASK;
    out.dsim_clock_lane_state =
        (out.dsim_link_status2 & EXYNOS_DSIM_LINK_STATUS2_CLK_LANE_MASK) >> 4;
    out.dsim_pll_stable =
        (out.dsim_link_status3 & EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE) != 0;
    out.dphy_tx_ready_hs_clock =
        (out.dsim_dphy_status & EXYNOS_DSIM_DPHY_TX_READY_HS_CLK) != 0;
    out.dphy_clock_ulps =
        (out.dsim_dphy_status & EXYNOS_DSIM_DPHY_ULPS_CLK) != 0;
    out.dphy_clock_stop_state =
        (out.dsim_dphy_status & EXYNOS_DSIM_DPHY_STOP_STATE_CLK) != 0;
    out.dphy_data_ulps_state =
        (out.dsim_dphy_status & EXYNOS_DSIM_DPHY_ULPS_DATA_MASK) >> 4;
    out.dphy_data_stop_state =
        out.dsim_dphy_status & EXYNOS_DSIM_DPHY_STOP_STATE_DATA_MASK;
    out.dphy_isolation_bypassed =
        (out.dphy_isolation & EXYNOS7904_DPHY0_ISOLATION_BYPASS) != 0;

    *snapshot = out;
    return EXYNOS_DISPLAY_READOUT_OK;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_READOUT_H */
