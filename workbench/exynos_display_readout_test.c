#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_display_readout.h"

struct fake_mmio {
    uint64_t addresses[8];
    uint32_t values[8];
    unsigned int calls;
    unsigned int fail_on_call;
};

static bool fake_read32(void *context, uint64_t address, uint32_t *value)
{
    struct fake_mmio *fake = context;
    unsigned int i;

    if (fake->calls == fake->fail_on_call)
        return false;

    if (fake->calls < 8u)
        fake->addresses[fake->calls] = address;
    fake->calls++;

    for (i = 0; i < 6u; ++i) {
        if (fake->addresses[i] == address) {
            *value = fake->values[i];
            return true;
        }
    }
    return false;
}

static struct exynos_display_readout_authority ready_authority(void)
{
    static const struct exynos_display_power_session power = { true };
    static const struct exynos_display_clock_session clocks = {
        EXYNOS_DISPLAY_CLK_REQUIRED, true
    };
    static const struct exynos_dphy_session dphy = {
        true, true, true
    };
    struct exynos_display_readout_authority authority = {
        true, true, &power, &clocks, &dphy
    };
    return authority;
}

static struct fake_mmio new_fake(void)
{
    struct fake_mmio fake = {
        {0}, {0}, 0u, UINT32_MAX
    };
    fake.values[0] = EXYNOS_DECON_GLOBAL_CONTROL_RUN_STATUS |
                     EXYNOS_DECON_GLOBAL_CONTROL_DECON_EN;
    fake.values[1] = EXYNOS_DSIM_LINK_STATUS0_VIDEO_ACTIVE | 321u;
    fake.values[2] = 2u << 4;
    fake.values[3] = EXYNOS_DSIM_LINK_STATUS3_PLL_STABLE;
    fake.values[4] = EXYNOS_DSIM_DPHY_TX_READY_HS_CLK |
                     EXYNOS_DSIM_DPHY_STOP_STATE_CLK |
                     (3u << 4) | 0x0fu;
    fake.values[5] = EXYNOS7904_DPHY0_ISOLATION_BYPASS;
    return fake;
}

static void snapshot_reads_only_verified_status_registers(void)
{
    struct fake_mmio fake = new_fake();
    const struct exynos_display_readout_io io = {
        &fake, fake_read32
    };
    struct exynos_display_readout_authority authority = ready_authority();
    struct exynos_display_readout_snapshot snapshot = { 0 };

    assert(exynos_display_readout_take(&io, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_OK);
    assert(fake.calls == 6u);
    assert(fake.addresses[0] ==
           EXYNOS7904_DECON_F_BASE + EXYNOS_DECON_GLOBAL_CONTROL_OFFSET);
    assert(fake.addresses[1] ==
           EXYNOS7904_DSIM0_BASE + EXYNOS_DSIM_LINK_STATUS0_OFFSET);
    assert(fake.addresses[2] ==
           EXYNOS7904_DSIM0_BASE + EXYNOS_DSIM_LINK_STATUS2_OFFSET);
    assert(fake.addresses[3] ==
           EXYNOS7904_DSIM0_BASE + EXYNOS_DSIM_LINK_STATUS3_OFFSET);
    assert(fake.addresses[4] ==
           EXYNOS7904_DSIM0_BASE + EXYNOS_DSIM_DPHY_STATUS_OFFSET);
    assert(fake.addresses[5] ==
           EXYNOS7904_MIPI_DPHY_BASE + EXYNOS_DPHY_ISOLATION_BYPASS_OFFSET);

    assert(snapshot.decon_running);
    assert(!snapshot.decon_idle);
    assert(snapshot.decon_enabled);
    assert(snapshot.dsim_video_active);
    assert(snapshot.dsim_current_line == 321u);
    assert(snapshot.dsim_clock_lane_state == 2u);
    assert(snapshot.dsim_pll_stable);
    assert(snapshot.dphy_tx_ready_hs_clock);
    assert(snapshot.dphy_clock_stop_state);
    assert(!snapshot.dphy_clock_ulps);
    assert(snapshot.dphy_data_ulps_state == 3u);
    assert(snapshot.dphy_data_stop_state == 0x0fu);
    assert(!exynos_display_dsim_lp_command_ready(&snapshot));
    assert(snapshot.dphy_isolation_bypassed);
}

static void access_requires_every_lease_and_ownership(void)
{
    struct fake_mmio fake = new_fake();
    const struct exynos_display_readout_io io = {
        &fake, fake_read32
    };
    struct exynos_display_readout_authority authority = ready_authority();
    struct exynos_display_readout_snapshot snapshot = { 0 };

    authority.register_ownership_confirmed = false;
    assert(exynos_display_readout_take(&io, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_NOT_READY);
    assert(fake.calls == 0u);

    authority = ready_authority();
    authority.power = NULL;
    assert(exynos_display_readout_take(&io, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_NOT_READY);
    assert(fake.calls == 0u);

    authority = ready_authority();
    authority.dphy = NULL;
    assert(exynos_display_readout_take(&io, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_NOT_READY);
    assert(fake.calls == 0u);
}

static void failed_read_does_not_publish_partial_snapshot(void)
{
    struct fake_mmio fake = new_fake();
    const struct exynos_display_readout_io io = {
        &fake, fake_read32
    };
    struct exynos_display_readout_authority authority = ready_authority();
    struct exynos_display_readout_snapshot snapshot = { 0 };
    snapshot.dsim_pll_stable = true;
    fake.fail_on_call = 3u;

    assert(exynos_display_readout_take(&io, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_READ_FAILED);
    assert(fake.calls == 3u);
    assert(snapshot.dsim_pll_stable);
}

static void malformed_arguments_are_refused(void)
{
    struct fake_mmio fake = new_fake();
    const struct exynos_display_readout_io io = {
        &fake, fake_read32
    };
    struct exynos_display_readout_authority authority = ready_authority();
    struct exynos_display_readout_snapshot snapshot = { 0 };

    assert(exynos_display_readout_take(NULL, &authority, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_BAD_ARGUMENT);
    assert(exynos_display_readout_take(&io, NULL, &snapshot) ==
           EXYNOS_DISPLAY_READOUT_BAD_ARGUMENT);
    assert(exynos_display_readout_take(&io, &authority, NULL) ==
           EXYNOS_DISPLAY_READOUT_BAD_ARGUMENT);
}


static void lp_command_readiness_requires_all_four_lanes(void)
{
    struct exynos_display_readout_snapshot snapshot = { 0 };

    snapshot.dsim_pll_stable = true;
    snapshot.dphy_clock_stop_state = true;
    snapshot.dphy_data_stop_state = 0x0fu;
    snapshot.dphy_data_ulps_state = 0u;
    assert(exynos_display_dsim_lp_command_ready(&snapshot));

    snapshot.dphy_data_stop_state = 0x07u;
    assert(!exynos_display_dsim_lp_command_ready(&snapshot));
    snapshot.dphy_data_stop_state = 0x0fu;
    snapshot.dphy_data_ulps_state = 0x01u;
    assert(!exynos_display_dsim_lp_command_ready(&snapshot));
    snapshot.dphy_data_ulps_state = 0u;
    snapshot.dphy_clock_ulps = true;
    assert(!exynos_display_dsim_lp_command_ready(&snapshot));
    snapshot.dphy_clock_ulps = false;
    snapshot.dsim_pll_stable = false;
    assert(!exynos_display_dsim_lp_command_ready(&snapshot));
}

int main(void)
{
    snapshot_reads_only_verified_status_registers();
    access_requires_every_lease_and_ownership();
    failed_read_does_not_publish_partial_snapshot();
    malformed_arguments_are_refused();
    lp_command_readiness_requires_all_four_lanes();
    puts("SM-T510 read-only display status: 5 scenarios passed");
    return 0;
}
