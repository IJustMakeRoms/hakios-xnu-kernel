/*
 * Exynos 7885/7904 DSIM DCS short-write transport.
 *
 * Register layout and packet-header encoding adapted from Samsung
 * regs-dsim.h, gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * This is deliberately a bounded transport primitive only. It does not
 * enable clocks, reset DSIM, configure lanes/PLL/PHY, or touch panel GPIOs.
 * Caller must establish and verify DSIM ownership and LP command mode first.
 */
#ifndef HAKIOS_EXYNOS_DSIM_TRANSPORT_H
#define HAKIOS_EXYNOS_DSIM_TRANSPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "exynos_hx8279d_commands.h"

#define EXYNOS_DSIM_INTSRC        0x50u
#define EXYNOS_DSIM_PKTHDR        0x58u
#define EXYNOS_DSIM_FIFOCTRL      0x68u
#define EXYNOS_DSIM_FIFO_EMPTY_PH (1u << 10)
/* Sticky DSIM faults reported by the vendor register block. */
#define EXYNOS_DSIM_INT_PH_FIFO_OVERFLOW (1u << 27)
#define EXYNOS_DSIM_INT_INVALID_SFR      (1u << 23)
#define EXYNOS_DSIM_INT_ABNORMAL_CMD     (1u << 22)
#define EXYNOS_DSIM_INT_LPRX_TIMEOUT     (1u << 21)
#define EXYNOS_DSIM_INT_BTA_TIMEOUT      (1u << 20)
#define EXYNOS_DSIM_TRANSPORT_ERROR_MASK \
    (EXYNOS_DSIM_INT_PH_FIFO_OVERFLOW | EXYNOS_DSIM_INT_INVALID_SFR | \
     EXYNOS_DSIM_INT_ABNORMAL_CMD | EXYNOS_DSIM_INT_LPRX_TIMEOUT | \
     EXYNOS_DSIM_INT_BTA_TIMEOUT)
#define EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM 0x15u
#define EXYNOS_DSIM_POLL_LIMIT   100000u

struct exynos_dsim_io {
    void *context;
    uint32_t (*read32)(void *context, uint32_t offset);
    void (*write32)(void *context, uint32_t offset, uint32_t value);
};

static inline bool
exynos_dsim_io_valid(const struct exynos_dsim_io *io)
{
    return io && io->read32 && io->write32;
}

/*
 * Do not clear sticky status here: interrupt status is write-one-to-clear,
 * and ownership of interrupt acknowledgement belongs to the DSIM controller.
 */
static inline bool
exynos_dsim_transport_error(const struct exynos_dsim_io *io)
{
    return !exynos_dsim_io_valid(io) ||
           (io->read32(io->context, EXYNOS_DSIM_INTSRC) &
            EXYNOS_DSIM_TRANSPORT_ERROR_MASK) != 0u;
}

/* Wait until the packet-header FIFO reports empty, aborting on DSIM faults. */
static inline bool
exynos_dsim_wait_header_empty(const struct exynos_dsim_io *io)
{
    uint32_t i;

    if (!exynos_dsim_io_valid(io))
        return false;

    for (i = 0; i < EXYNOS_DSIM_POLL_LIMIT; ++i) {
        if (exynos_dsim_transport_error(io))
            return false;
        if (io->read32(io->context, EXYNOS_DSIM_FIFOCTRL) &
            EXYNOS_DSIM_FIFO_EMPTY_PH)
            return !exynos_dsim_transport_error(io);
    }
    return false;
}

/*
 * Send one DCS short-write-with-parameter packet (data type 0x15).
 * This only queues the packet; it does not start/configure the DSIM link.
 */
static inline bool
exynos_dsim_write_dcs_short(
    const struct exynos_dsim_io *io, uint8_t command, uint8_t parameter)
{
    uint32_t header;

    if (!exynos_dsim_io_valid(io) || command == 0u ||
        exynos_dsim_transport_error(io))
        return false;

    if (!exynos_dsim_wait_header_empty(io))
        return false;

    header = ((uint32_t)parameter << 16) |
             ((uint32_t)command << 8) |
             EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM;
    io->write32(io->context, EXYNOS_DSIM_PKTHDR, header);

    return true;
}

/*
 * Adapter for exynos_dsim_dcs_io.write_packet. The transport primitive
 * currently supports only the two-byte DCS short-write-with-parameter form.
 * Long writes and command-only writes must not be silently misencoded.
 */
static inline bool
exynos_dsim_dcs_write_packet(void *context, uint8_t data_type,
                             const uint8_t *payload,
                             size_t payload_length)
{
    const struct exynos_dsim_io *io = context;

    if (!exynos_dsim_io_valid(io) || !payload ||
        data_type != EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM ||
        payload_length != 2u)
        return false;

    return exynos_dsim_write_dcs_short(io, payload[0], payload[1]);
}

static inline bool
exynos_dsim_write_dcs_table(
    const struct exynos_dsim_io *io,
    const struct exynos_hx8279d_dsi_command *commands,
    uint32_t count)
{
    uint32_t i;

    if (!exynos_dsim_io_valid(io) ||
        !exynos_hx8279d_commands_valid(commands, count))
        return false;

    for (i = 0; i < count; ++i) {
        if (!exynos_dsim_write_dcs_short(
                io, commands[i].command, commands[i].parameter))
            return false;
    }

    return exynos_dsim_wait_header_empty(io);
}

#endif /* HAKIOS_EXYNOS_DSIM_TRANSPORT_H */
