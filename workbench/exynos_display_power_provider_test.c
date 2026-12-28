#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_display_power_provider.h"

struct fake_power_provider {
    unsigned int gets;
    unsigned int puts;
    uint32_t last_cal_id;
    uint32_t last_secure_resource;
    bool allow_get;
};

static bool fake_get(void *context, uint32_t cal_id, uint32_t secure_resource)
{
    struct fake_power_provider *fake = context;
    fake->gets++;
    fake->last_cal_id = cal_id;
    fake->last_secure_resource = secure_resource;
    return fake->allow_get;
}

static void fake_put(void *context, uint32_t cal_id, uint32_t secure_resource)
{
    struct fake_power_provider *fake = context;
    fake->puts++;
    fake->last_cal_id = cal_id;
    fake->last_secure_resource = secure_resource;
}

static void acquire_release_uses_provider_reference(void)
{
    struct fake_power_provider fake = { 0u, 0u, 0u, 0u, true };
    const struct exynos_display_power_provider provider = {
        &fake, fake_get, fake_put
    };
    struct exynos_display_power_session session = { false };

    assert(EXYNOS7904_DISPAUD_DOMAIN_BASE == 0x11C84020u);
    assert(EXYNOS7904_DISPAUD_DOMAIN_SIZE == 0x20u);
    assert(EXYNOS7904_DISPAUD_CAL_ID == 0xB1380000u);
    assert(EXYNOS7904_DISPAUD_NEED_SMC == 0x148F0000u);
    assert(EXYNOS7904_DISPAUD_POWER_DOWN_POLICY == 0x1u);
    assert(exynos_dispaud_power_down_allowed(false, false));
    assert(!exynos_dispaud_power_down_allowed(true, false));
    assert(!exynos_dispaud_power_down_allowed(false, true));
    assert(!exynos_dispaud_power_down_allowed(true, true));

    assert(exynos_display_power_session_get(&provider, &session) ==
           EXYNOS_DISPLAY_POWER_OK);
    assert(exynos_display_power_session_ready(&session));
    assert(fake.gets == 1u && fake.puts == 0u);
    assert(fake.last_cal_id == EXYNOS7904_DISPAUD_CAL_ID);
    assert(fake.last_secure_resource == EXYNOS7904_DISPAUD_NEED_SMC);

    assert(exynos_display_power_session_get(&provider, &session) ==
           EXYNOS_DISPLAY_POWER_BUSY);
    assert(fake.gets == 1u);

    assert(exynos_display_power_session_put(&provider, &session) ==
           EXYNOS_DISPLAY_POWER_OK);
    assert(!exynos_display_power_session_ready(&session));
    assert(fake.puts == 1u);
}

static void failed_acquire_does_not_create_lease(void)
{
    struct fake_power_provider fake = { 0u, 0u, 0u, 0u, false };
    const struct exynos_display_power_provider provider = {
        &fake, fake_get, fake_put
    };
    struct exynos_display_power_session session = { false };

    assert(exynos_display_power_session_get(&provider, &session) ==
           EXYNOS_DISPLAY_POWER_FAILED);
    assert(!exynos_display_power_session_ready(&session));
    assert(fake.gets == 1u && fake.puts == 0u);
}

static void invalid_provider_is_rejected(void)
{
    struct exynos_display_power_session session = { false };
    const struct exynos_display_power_provider no_put = {
        NULL, fake_get, NULL
    };

    assert(exynos_display_power_session_get(&no_put, &session) ==
           EXYNOS_DISPLAY_POWER_BAD_ARGUMENT);
    assert(exynos_display_power_session_put(NULL, &session) ==
           EXYNOS_DISPLAY_POWER_BAD_ARGUMENT);
}

int main(void)
{
    acquire_release_uses_provider_reference();
    failed_acquire_does_not_create_lease();
    invalid_provider_is_rejected();
    puts("SM-T510 DISPAUD power provider: 3 scenarios passed");
    return 0;
}
