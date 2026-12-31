/*
 * SM-T510 Exynos DSIM low-power DCS command transport.
 *
 * This is the transport boundary for the HX8279D panel port. It deliberately
 * does not configure DSIM, clocks, PHY, GPIOs or panel power. A board adapter
 * may provide write_packet only after it has established controller ownership
 * and verified the live link state.
 */
#ifndef HAKIOS_EXYNOS_DSIM_DCS_H
#define HAKIOS_EXYNOS_DSIM_DCS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "exynos_display_readout.h"

#define EXYNOS_DSIM_DCS_OK                 0
#define EXYNOS_DSIM_DCS_BAD_ARGUMENT      -1
#define EXYNOS_DSIM_DCS_LINK_NOT_READY    -2
#define EXYNOS_DSIM_DCS_WRITE_FAILED     -3
#define EXYNOS_DSIM_DCS_MAX_PAYLOAD       256u

/* MIPI-DSI packet data types used for DCS writes. */
#define EXYNOS_DSIM_DT_DCS_SHORT_WRITE        0x05u
#define EXYNOS_DSIM_DT_DCS_SHORT_WRITE_PARAM  0x15u
#define EXYNOS_DSIM_DT_DCS_LONG_WRITE         0x39u

struct exynos_dsim_dcs_io {
    void *context;
    bool (*write_packet)(void *context, uint8_t data_type,
                         const uint8_t *payload, size_t payload_length);
};

struct exynos_dsim_dcs_authority {
    bool register_ownership_confirmed;
    bool mmio_mapped;
    const struct exynos_display_readout_authority *readout;
    const struct exynos_display_readout_snapshot *snapshot;
};

static inline bool
exynos_dsim_dcs_authority_ready(
    const struct exynos_dsim_dcs_authority *authority)
{
    return authority &&
           authority->register_ownership_confirmed &&
           authority->mmio_mapped &&
           exynos_display_readout_authority_ready(authority->readout) &&
           authority->snapshot &&
           exynos_display_dsim_lp_command_ready(authority->snapshot);
}

/*
 * Send one DCS command. Payload includes the DCS command byte. The transport
 * callback owns packet FIFO handling and must return false on any timeout or
 * controller error. No retries are hidden here, so callers cannot mistake a
 * partially accepted command stream for success.
 */
static inline int
exynos_dsim_dcs_write(
    const struct exynos_dsim_dcs_io *io,
    const struct exynos_dsim_dcs_authority *authority,
    const uint8_t *payload, size_t payload_length)
{
    uint8_t data_type;

    if (!io || !io->write_packet || !payload ||
        payload_length == 0u ||
        payload_length > EXYNOS_DSIM_DCS_MAX_PAYLOAD)
        return EXYNOS_DSIM_DCS_BAD_ARGUMENT;

    if (!exynos_dsim_dcs_authority_ready(authority))
        return EXYNOS_DSIM_DCS_LINK_NOT_READY;

    if (payload_length == 1u)
        data_type = EXYNOS_DSIM_DT_DCS_SHORT_WRITE;
    else if (payload_length == 2u)
        data_type = EXYNOS_DSIM_DT_DCS_SHORT_WRITE_PARAM;
    else
        data_type = EXYNOS_DSIM_DT_DCS_LONG_WRITE;

    return io->write_packet(io->context, data_type, payload,
                            payload_length) ?
           EXYNOS_DSIM_DCS_OK : EXYNOS_DSIM_DCS_WRITE_FAILED;
}

#endif /* HAKIOS_EXYNOS_DSIM_DCS_H */
