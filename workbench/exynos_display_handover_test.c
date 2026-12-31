#include <assert.h>
#include <stdio.h>
#include "../drivers/board/exynos_display_handover.h"

static void live_firmware_display_is_preserved(void)
{
    struct exynos_display_readout_snapshot s = {0};
    s.decon_running = true;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_PRESERVE);
    s.decon_running = false;
    s.dsim_video_active = true;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_PRESERVE);
    s.dsim_video_active = false;
    s.dsim_pll_stable = true;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_PRESERVE);
}

static void cold_candidate_requires_idle_and_consistent_lanes(void)
{
    struct exynos_display_readout_snapshot s = {0};
    s.decon_idle = true;
    s.dphy_clock_stop_state = true;
    s.dphy_data_stop_state = 0x0fu;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_COLD_INIT_CANDIDATE);
    s.dphy_data_stop_state = 0x07u;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_UNCERTAIN);
    s.dphy_clock_stop_state = false;
    s.dphy_clock_ulps = true;
    s.dphy_data_ulps_state = 0x0fu;
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_COLD_INIT_CANDIDATE);
}

static void unknown_or_missing_state_fails_closed(void)
{
    struct exynos_display_readout_snapshot s = {0};
    assert(exynos_display_handover_classify(NULL) ==
           EXYNOS_DISPLAY_HANDOVER_BAD_ARGUMENT);
    assert(exynos_display_handover_classify(&s) ==
           EXYNOS_DISPLAY_HANDOVER_UNCERTAIN);
}

int main(void)
{
    live_firmware_display_is_preserved();
    cold_candidate_requires_idle_and_consistent_lanes();
    unknown_or_missing_state_fails_closed();
    puts("Exynos display handover: 3 scenarios passed");
    return 0;
}
