#include <assert.h>
#include <stdio.h>
#include "../drivers/board/exynos_dsim_handover.h"

static struct exynos_dsim_handover_state base_state(void)
{
    struct exynos_dsim_handover_state state = {
        .register_ownership_confirmed = true,
        .dsim_in_bootloader_init_state = false,
        .pll_stable = false,
        .phy_provider_acquired = true,
        .display_clocks_ready = true,
        .panel_rails_ready = true,
        .data_lane_count = EXYNOS7904_DSI_DATA_LANES
    };
    return state;
}

static void stable_bootloader_link_is_preserved(void)
{
    struct exynos_dsim_handover_state state = base_state();
    state.dsim_in_bootloader_init_state = true;
    state.pll_stable = true;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_KEEP_FIRMWARE_LINK);
}

static void incomplete_resources_refuse_link_reset(void)
{
    struct exynos_dsim_handover_state state = base_state();

    state.phy_provider_acquired = false;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_REFUSE);

    state = base_state();
    state.display_clocks_ready = false;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_REFUSE);

    state = base_state();
    state.panel_rails_ready = false;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_REFUSE);

    state = base_state();
    state.data_lane_count = 3u;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_REFUSE);
}

static void reset_requires_lp11(void)
{
    assert(!exynos_dsim_panel_reset_allowed(true, true, false));
    assert(!exynos_dsim_panel_reset_allowed(true, false, true));
    assert(!exynos_dsim_panel_reset_allowed(false, true, true));
    assert(exynos_dsim_panel_reset_allowed(true, true, true));
}

static void cold_link_requires_resources(void)
{
    struct exynos_dsim_handover_state state = base_state();
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_INITIALIZE_LINK);

    state.register_ownership_confirmed = false;
    assert(exynos_dsim_choose_handover(&state) ==
           EXYNOS_DSIM_HANDOVER_REFUSE);
}

int main(void)
{
    stable_bootloader_link_is_preserved();
    incomplete_resources_refuse_link_reset();
    reset_requires_lp11();
    cold_link_requires_resources();
    puts("SM-T510 DSIM handover: 4 scenarios passed");
    return 0;
}
