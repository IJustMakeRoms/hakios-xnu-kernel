#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "../drivers/board/exynos_dphy_provider.h"

struct fake_phy {
    char events[16];
    unsigned int event_count;
    bool firmware_initialised;
    bool allow_init;
    bool allow_on;
    bool allow_off;
};

static void event(struct fake_phy *fake, char value)
{
    assert(fake->event_count < sizeof(fake->events));
    fake->events[fake->event_count++] = value;
}

static bool fake_init(void *context, uint32_t index, bool *firmware_initialised)
{
    struct fake_phy *fake = context;
    assert(index == EXYNOS7904_DPHY0_INDEX);
    event(fake, 'I');
    *firmware_initialised = fake->firmware_initialised;
    return fake->allow_init;
}

static bool fake_on(void *context, uint32_t index)
{
    struct fake_phy *fake = context;
    assert(index == EXYNOS7904_DPHY0_INDEX);
    event(fake, 'N');
    return fake->allow_on;
}

static bool fake_off(void *context, uint32_t index)
{
    struct fake_phy *fake = context;
    assert(index == EXYNOS7904_DPHY0_INDEX);
    event(fake, 'O');
    return fake->allow_off;
}

static void fake_exit(void *context, uint32_t index)
{
    struct fake_phy *fake = context;
    assert(index == EXYNOS7904_DPHY0_INDEX);
    event(fake, 'X');
}

static struct fake_phy new_fake(void)
{
    struct fake_phy fake = {
        {0}, 0u, false, true, true, true
    };
    return fake;
}

static void successful_lease_preserves_firmware_state(void)
{
    struct fake_phy fake = new_fake();
    const struct exynos_dphy_provider provider = {
        &fake, fake_init, fake_on, fake_off, fake_exit
    };
    struct exynos_dphy_session session = { false, false, false };

    fake.firmware_initialised = true;
    assert(exynos_dphy_session_acquire(&provider, &session) ==
           EXYNOS_DPHY_LEASE_OK);
    assert(exynos_dphy_session_ready(&session));
    assert(session.firmware_phy_already_initialised);
    assert(fake.event_count == 2u);
    assert(fake.events[0] == 'I' && fake.events[1] == 'N');

    assert(exynos_dphy_session_release(&provider, &session) ==
           EXYNOS_DPHY_LEASE_OK);
    assert(!exynos_dphy_session_ready(&session));
    assert(fake.event_count == 4u);
    assert(fake.events[2] == 'O' && fake.events[3] == 'X');
}

static void failed_power_on_exits_prepared_phy(void)
{
    struct fake_phy fake = new_fake();
    const struct exynos_dphy_provider provider = {
        &fake, fake_init, fake_on, fake_off, fake_exit
    };
    struct exynos_dphy_session session = { false, false, false };

    fake.allow_on = false;
    assert(exynos_dphy_session_acquire(&provider, &session) ==
           EXYNOS_DPHY_LEASE_FAILED);
    assert(!exynos_dphy_session_ready(&session));
    assert(fake.event_count == 3u);
    assert(fake.events[0] == 'I' && fake.events[1] == 'N' &&
           fake.events[2] == 'X');
}

static void failed_power_off_keeps_lease_active(void)
{
    struct fake_phy fake = new_fake();
    const struct exynos_dphy_provider provider = {
        &fake, fake_init, fake_on, fake_off, fake_exit
    };
    struct exynos_dphy_session session = { false, false, false };

    assert(exynos_dphy_session_acquire(&provider, &session) ==
           EXYNOS_DPHY_LEASE_OK);
    fake.allow_off = false;
    assert(exynos_dphy_session_release(&provider, &session) ==
           EXYNOS_DPHY_LEASE_FAILED);
    assert(exynos_dphy_session_ready(&session));
    assert(fake.events[fake.event_count - 1u] == 'O');
}

static void bad_args_and_duplicate_acquire_are_refused(void)
{
    struct fake_phy fake = new_fake();
    const struct exynos_dphy_provider provider = {
        &fake, fake_init, fake_on, fake_off, fake_exit
    };
    struct exynos_dphy_session session = { false, false, false };
    const struct exynos_dphy_provider incomplete = {
        &fake, fake_init, fake_on, NULL, fake_exit
    };

    assert(exynos_dphy_session_acquire(NULL, &session) ==
           EXYNOS_DPHY_LEASE_BAD_ARGUMENT);
    assert(exynos_dphy_session_acquire(&incomplete, &session) ==
           EXYNOS_DPHY_LEASE_BAD_ARGUMENT);
    assert(exynos_dphy_session_acquire(&provider, &session) ==
           EXYNOS_DPHY_LEASE_OK);
    assert(exynos_dphy_session_acquire(&provider, &session) ==
           EXYNOS_DPHY_LEASE_BUSY);
}

int main(void)
{
    assert(EXYNOS7904_DPHY0_ISOLATION_OFFSET == 0x678u);
    assert(EXYNOS7904_DPHY0_ISOLATION_BYPASS == 1u);
    assert(EXYNOS7904_DPHY0_IS_SHARED_M4S4 == 1u);
    successful_lease_preserves_firmware_state();
    failed_power_on_exits_prepared_phy();
    failed_power_off_keeps_lease_active();
    bad_args_and_duplicate_acquire_are_refused();
    puts("SM-T510 D-PHY provider: 4 scenarios passed");
    return 0;
}
