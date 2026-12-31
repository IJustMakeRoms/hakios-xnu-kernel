#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_hx8279d_panel.h"

struct fake_panel {
    unsigned int sends;
    unsigned int delays;
    uint8_t commands[32];
    uint8_t parameters[32];
    uint32_t delay_values[8];
    bool fail_send;
    bool fail_delay;
};

static bool fake_send(void *context, const uint8_t *payload, size_t length)
{
    struct fake_panel *fake = context;
    assert(length == 2u);
    if (fake->sends < 32u) {
        fake->commands[fake->sends] = payload[0];
        fake->parameters[fake->sends] = payload[1];
    }
    fake->sends++;
    return !fake->fail_send;
}

static bool fake_delay(void *context, uint32_t milliseconds)
{
    struct fake_panel *fake = context;
    if (fake->delays < 8u)
        fake->delay_values[fake->delays] = milliseconds;
    fake->delays++;
    return !fake->fail_delay;
}

static void init_requires_transport_and_variant_table(void)
{
    struct fake_panel fake = { 0 };
    const struct exynos_hx8279d_panel_io io = {
        &fake, fake_send, fake_delay
    };
    struct exynos_hx8279d_panel panel = { &io, false, false, false };
    const struct exynos_hx8279d_command table[] = { { 0xB0, 0x01 } };

    assert(exynos_hx8279d_initialize(&panel, table, 1u) ==
           EXYNOS_HX8279D_NOT_READY);
    assert(fake.sends == 0u);
    panel.transport_ready = true;
    assert(exynos_hx8279d_initialize(&panel, NULL, 0u) ==
           EXYNOS_HX8279D_BAD_ARGUMENT);
    assert(fake.sends == 0u);
}

static void init_and_display_lifecycle_are_ordered(void)
{
    struct fake_panel fake = { 0 };
    const struct exynos_hx8279d_panel_io io = {
        &fake, fake_send, fake_delay
    };
    struct exynos_hx8279d_panel panel = { &io, true, false, false };
    const struct exynos_hx8279d_command table[] = {
        { 0xB0, 0x01 }, { 0xC8, 0x00 }
    };

    assert(exynos_hx8279d_initialize(&panel, table, 2u) == 0);
    assert(panel.initialized && !panel.display_enabled);
    assert(fake.sends == 10u);
    assert(fake.commands[0] == 0xB0u && fake.parameters[0] == 0x05u);
    assert(fake.commands[1] == 0xB1u && fake.parameters[1] == 0xE5u);
    assert(fake.commands[8] == 0xB0u && fake.parameters[8] == 0x01u);
    assert(fake.commands[9] == 0xC8u && fake.parameters[9] == 0x00u);
    assert(fake.delays == 1u && fake.delay_values[0] == 110u);

    assert(exynos_hx8279d_display_on(&panel) == 0);
    assert(panel.display_enabled);
    assert(fake.commands[10] == 0xB0u && fake.commands[11] == 0xB3u);
    assert(fake.parameters[11] == 0x08u);
    assert(fake.delay_values[1] == 40u);

    assert(exynos_hx8279d_display_off(&panel) == 0);
    assert(!panel.initialized && !panel.display_enabled);
    assert(fake.commands[12] == 0xB0u && fake.commands[13] == 0xB3u);
    assert(fake.commands[14] == 0xB2u);
    assert(fake.delay_values[2] == 50u);
    assert(fake.delay_values[3] == 120u);
}

static void failures_do_not_mark_panel_ready(void)
{
    struct fake_panel fake = { 0 };
    const struct exynos_hx8279d_panel_io io = {
        &fake, fake_send, fake_delay
    };
    struct exynos_hx8279d_panel panel = { &io, true, false, false };
    const struct exynos_hx8279d_command table[] = { { 0xB0, 0x01 } };

    fake.fail_send = true;
    assert(exynos_hx8279d_initialize(&panel, table, 1u) ==
           EXYNOS_HX8279D_SEND_FAILED);
    assert(!panel.initialized);

    fake.fail_send = false;
    fake.sends = 0u;
    fake.fail_delay = true;
    assert(exynos_hx8279d_initialize(&panel, table, 1u) ==
           EXYNOS_HX8279D_DELAY_FAILED);
    assert(!panel.initialized);
}

int main(void)
{
    init_requires_transport_and_variant_table();
    init_and_display_lifecycle_are_ordered();
    failures_do_not_mark_panel_ready();
    puts("SM-T510 HX8279D panel sequencer: 3 scenarios passed");
    return 0;
}
