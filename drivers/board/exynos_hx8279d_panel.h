/*
 * HX8279D panel command sequencer for the SM-T510 display port.
 *
 * The vendor panel driver separates its DSIM packet transport from the
 * panel's two-byte register table. This sequencer preserves that boundary:
 * board code supplies the verified variant table and a DCS sender, while
 * this file owns ordered preamble/on/off sequencing and delays.
 *
 * No GPIO, regulator, reset, clock, DPHY or DECON register is touched here.
 */
#ifndef HAKIOS_EXYNOS_HX8279D_PANEL_H
#define HAKIOS_EXYNOS_HX8279D_PANEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EXYNOS_HX8279D_OK                 0
#define EXYNOS_HX8279D_BAD_ARGUMENT      -1
#define EXYNOS_HX8279D_NOT_READY         -2
#define EXYNOS_HX8279D_SEND_FAILED       -3
#define EXYNOS_HX8279D_DELAY_FAILED      -4

struct exynos_hx8279d_command {
    uint8_t command;
    uint8_t parameter;
};

struct exynos_hx8279d_panel_io {
    void *context;
    bool (*send_dcs)(void *context, const uint8_t *payload, size_t length);
    bool (*delay_ms)(void *context, uint32_t milliseconds);
};

struct exynos_hx8279d_panel {
    const struct exynos_hx8279d_panel_io *io;
    bool transport_ready;
    bool initialized;
    bool display_enabled;
};

static inline int
exynos_hx8279d_send_pair(struct exynos_hx8279d_panel *panel,
                         uint8_t command, uint8_t parameter)
{
    const uint8_t payload[2] = { command, parameter };

    if (!panel || !panel->io || !panel->io->send_dcs)
        return EXYNOS_HX8279D_BAD_ARGUMENT;
    if (!panel->transport_ready)
        return EXYNOS_HX8279D_NOT_READY;
    return panel->io->send_dcs(panel->io->context, payload,
                                sizeof(payload)) ?
           EXYNOS_HX8279D_OK : EXYNOS_HX8279D_SEND_FAILED;
}

static inline int
exynos_hx8279d_delay(struct exynos_hx8279d_panel *panel,
                     uint32_t milliseconds)
{
    if (!panel || !panel->io || !panel->io->delay_ms)
        return EXYNOS_HX8279D_BAD_ARGUMENT;
    return panel->io->delay_ms(panel->io->context, milliseconds) ?
           EXYNOS_HX8279D_OK : EXYNOS_HX8279D_DELAY_FAILED;
}

/*
 * Apply the vendor HX8279D setup preamble, then the board's exact vendor
 * register table. The caller must select the matching panel variant; this
 * routine intentionally has no guessed default gamma/voltage table.
 */
static inline int
exynos_hx8279d_initialize(
    struct exynos_hx8279d_panel *panel,
    const struct exynos_hx8279d_command *variant_table,
    size_t variant_table_count)
{
    size_t i;
    int result;

    if (!panel || !panel->io || !panel->io->send_dcs ||
        !panel->io->delay_ms || !variant_table ||
        variant_table_count == 0u)
        return EXYNOS_HX8279D_BAD_ARGUMENT;
    if (!panel->transport_ready)
        return EXYNOS_HX8279D_NOT_READY;
    if (panel->initialized)
        return EXYNOS_HX8279D_OK;

    /* HX8279D vendor driver: table 5, EoTP, TLPX, screen-off, backlight-off. */
    if ((result = exynos_hx8279d_send_pair(panel, 0xB0, 0x05)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB1, 0xE5)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB3, 0x52)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB0, 0x00)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB3, 0x88)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB0, 0x04)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB8, 0x00)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB0, 0x00)) != 0)
        return result;

    for (i = 0; i < variant_table_count; ++i) {
        result = exynos_hx8279d_send_pair(panel,
                    variant_table[i].command,
                    variant_table[i].parameter);
        if (result != EXYNOS_HX8279D_OK)
            return result;
    }

    result = exynos_hx8279d_delay(panel, 110u);
    if (result != EXYNOS_HX8279D_OK)
        return result;

    panel->initialized = true;
    panel->display_enabled = false;
    return EXYNOS_HX8279D_OK;
}

static inline int
exynos_hx8279d_display_on(struct exynos_hx8279d_panel *panel)
{
    int result;

    if (!panel || !panel->initialized)
        return EXYNOS_HX8279D_NOT_READY;
    if (panel->display_enabled)
        return EXYNOS_HX8279D_OK;

    if ((result = exynos_hx8279d_send_pair(panel, 0xB0, 0x00)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB3, 0x08)) != 0 ||
        (result = exynos_hx8279d_delay(panel, 40u)) != 0)
        return result;

    panel->display_enabled = true;
    return EXYNOS_HX8279D_OK;
}

static inline int
exynos_hx8279d_display_off(struct exynos_hx8279d_panel *panel)
{
    int result;

    if (!panel || !panel->initialized)
        return EXYNOS_HX8279D_NOT_READY;
    if (!panel->display_enabled)
        return EXYNOS_HX8279D_OK;

    if ((result = exynos_hx8279d_send_pair(panel, 0xB0, 0x00)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB3, 0x8C)) != 0 ||
        (result = exynos_hx8279d_delay(panel, 50u)) != 0 ||
        (result = exynos_hx8279d_send_pair(panel, 0xB2, 0x00)) != 0 ||
        (result = exynos_hx8279d_delay(panel, 120u)) != 0)
        return result;

    panel->display_enabled = false;
    panel->initialized = false;
    return EXYNOS_HX8279D_OK;
}

#endif /* HAKIOS_EXYNOS_HX8279D_PANEL_H */
