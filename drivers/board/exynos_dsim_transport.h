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
#include <stdint.h>
#include "exynos_hx8279d_commands.h"

#define EXYNOS_DSIM_PKTHDR       0x58u
#define EXYNOS_DSIM_FIFOCTRL     0x68u
#define EXYNOS_DSIM_FIFO_EMPTY_PH (1u << 10)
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

/* Wait until the packet-header FIFO reports empty. */
static inline bool
exynos_dsim_wait_header_empty(const struct exynos_dsim_io *io)
{
    uint32_t i;

    if (!exynos_dsim_io_valid(io))
        return false;

    for (i = 0; i < EXYNOS_DSIM_POLL_LIMIT; ++i) {
        if (io->read32(io->context, EXYNOS_DSIM_FIFOCTRL) &
            EXYNOS_DSIM_FIFO_EMPTY_PH)
            return true;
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

    if (!exynos_dsim_io_valid(io) || command == 0u)
        return false;

    if (!exynos_dsim_wait_header_empty(io))
        return false;

    header = ((uint32_t)parameter << 16) |
             ((uint32_t)command << 8) |
             EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM;
    io->write32(io->context, EXYNOS_DSIM_PKTHDR, header);

    return true;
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
