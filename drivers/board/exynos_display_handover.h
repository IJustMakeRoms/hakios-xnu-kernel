/*
 * HX8279D bootloader handover policy for the SM-T510.
 *
 * Samsung's HX8279D driver owns a long vendor-specific command table. HakiOS
 * must not replay that table over a live bootloader-configured panel. This
 * helper classifies the read-only DSIM/DECON snapshot and chooses preservation
 * or a fail-closed result; it never sends DSI commands or resets the panel.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_HANDOVER_H
#define HAKIOS_EXYNOS_DISPLAY_HANDOVER_H

#include <stdbool.h>
#include "exynos_display_readout.h"

enum exynos_display_handover_result {
    EXYNOS_DISPLAY_HANDOVER_BAD_ARGUMENT = -1,
    EXYNOS_DISPLAY_HANDOVER_UNCERTAIN = 0,
    EXYNOS_DISPLAY_HANDOVER_PRESERVE = 1,
    EXYNOS_DISPLAY_HANDOVER_COLD_INIT_CANDIDATE = 2
};

/*
 * A running DECON, active video stream, or stable DSIM PLL is evidence that
 * firmware already owns a live link. Preserve it without issuing panel init.
 * Mixed/partial lane state is uncertain and must not trigger a reset.
 */
static inline enum exynos_display_handover_result
exynos_display_handover_classify(
    const struct exynos_display_readout_snapshot *snapshot)
{
    bool decon_live, dsim_live, lanes_stopped, lanes_ulps;

    if (snapshot == 0)
        return EXYNOS_DISPLAY_HANDOVER_BAD_ARGUMENT;

    decon_live = snapshot->decon_running || snapshot->decon_enabled;
    dsim_live = snapshot->dsim_video_active || snapshot->dsim_pll_stable ||
                snapshot->dphy_tx_ready_hs_clock;

    if (decon_live || dsim_live)
        return EXYNOS_DISPLAY_HANDOVER_PRESERVE;

    lanes_stopped = snapshot->dphy_clock_stop_state &&
                    snapshot->dphy_data_stop_state == 0x0fu;
    lanes_ulps = snapshot->dphy_clock_ulps &&
                 snapshot->dphy_data_ulps_state == 0x0fu;

    if (snapshot->decon_idle && (lanes_stopped || lanes_ulps))
        return EXYNOS_DISPLAY_HANDOVER_COLD_INIT_CANDIDATE;

    return EXYNOS_DISPLAY_HANDOVER_UNCERTAIN;
}

/*
 * Even a cold-init candidate is not permission to reset or initialise the
 * panel. The board driver must separately establish GPIO/regulator ownership,
 * panel identity, DSIM command transport, and safe power/clock sequencing.
 */

#endif /* HAKIOS_EXYNOS_DISPLAY_HANDOVER_H */
