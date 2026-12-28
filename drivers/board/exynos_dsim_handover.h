/*
 * SM-T510 DSIM0 and MIPI D-PHY facts plus conservative bootloader handover.
 *
 * The vendor driver powers the PHY through the PHY framework, checks the
 * bootloader-left DSIM PLL, and skips DSIM/DPHY reset when it is already stable.
 * When a reset is needed, panel reset is performed only after LP-11 is ready.
 *
 * This header only chooses a policy. It does not map registers, toggle
 * isolation, reset the PHY, drive panel GPIOs, or send panel commands.
 */
#ifndef HAKIOS_EXYNOS_DSIM_HANDOVER_H
#define HAKIOS_EXYNOS_DSIM_HANDOVER_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS7904_DSIM0_PHYS_BASE             0x14870000u
#define EXYNOS7904_DSIM0_PHYS_SIZE             0x100u
#define EXYNOS7904_MIPI_DPHY_PMU_BASE          0x11C80000u
#define EXYNOS7904_MIPI_DPHY_ISOLATION_OFFSET  0x678u
#define EXYNOS7904_MIPI_DPHY_ISOLATION_BIT     (1u << 0)
#define EXYNOS7904_MIPI_DPHY_OWNER_DSI         0u
#define EXYNOS7904_DSI_DATA_LANES              4u

enum exynos_dsim_handover_action {
    EXYNOS_DSIM_HANDOVER_REFUSE = 0,
    EXYNOS_DSIM_HANDOVER_KEEP_FIRMWARE_LINK = 1,
    EXYNOS_DSIM_HANDOVER_INITIALIZE_LINK = 2
};

struct exynos_dsim_handover_state {
    bool register_ownership_confirmed;
    bool dsim_in_bootloader_init_state;
    bool pll_stable;
    bool phy_provider_acquired;
    bool display_clocks_ready;
    bool panel_rails_ready;
    uint32_t data_lane_count;
};

/*
 * Prefer firmware handover when DSIM is still in its bootloader-init state
 * and the PLL is stable. Do not reset a working bootloader link unnecessarily.
 * Otherwise, a new link may be initialised only with its PHY, clocks and panel
 * rails already acquired and the supported 4-lane configuration confirmed.
 */
static inline enum exynos_dsim_handover_action
exynos_dsim_choose_handover(
    const struct exynos_dsim_handover_state *state)
{
    if (!state || !state->register_ownership_confirmed ||
        state->data_lane_count != EXYNOS7904_DSI_DATA_LANES)
        return EXYNOS_DSIM_HANDOVER_REFUSE;

    if (!state->phy_provider_acquired ||
        !state->display_clocks_ready ||
        !state->panel_rails_ready)
        return EXYNOS_DSIM_HANDOVER_REFUSE;

    if (state->dsim_in_bootloader_init_state && state->pll_stable)
        return EXYNOS_DSIM_HANDOVER_KEEP_FIRMWARE_LINK;

    return EXYNOS_DSIM_HANDOVER_INITIALIZE_LINK;
}

/* The vendor sequence explicitly places panel reset after DSI LP-11. */
static inline bool
exynos_dsim_panel_reset_allowed(bool register_ownership_confirmed,
                                bool panel_rails_ready,
                                bool lp11_confirmed)
{
    return register_ownership_confirmed &&
           panel_rails_ready &&
           lp11_confirmed;
}

#endif /* HAKIOS_EXYNOS_DSIM_HANDOVER_H */
