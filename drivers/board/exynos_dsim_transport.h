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
#define EXYNOS_DSIM_CMD_CONFIG    0x80u
#define EXYNOS_DSIM_PACKET_GO_EN  (1u << 16)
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
#define EXYNOS_DSIM_DCS_SHORT_WRITE       0x05u
#define EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM 0x15u
#define EXYNOS_DSIM_DCS_LONG_WRITE        0x39u
#define EXYNOS_DSIM_PAYLOAD               0x5cu
#define EXYNOS_DSIM_FIFO_EMPTY_PL         (1u << 8)
#define EXYNOS_DSIM_LONG_WRITE_MAX        2048u
#define EXYNOS_DSIM_POLL_LIMIT            100000u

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
 * and interrupt acknowledgement belongs to the DSIM controller owner.
 */
static inline bool
exynos_dsim_transport_error(const struct exynos_dsim_io *io)
{
    return !exynos_dsim_io_valid(io) ||
           (io->read32(io->context, EXYNOS_DSIM_INTSRC) &
            EXYNOS_DSIM_TRANSPORT_ERROR_MASK) != 0u;
}

static inline bool
exynos_dsim_wait_fifo_bit(const struct exynos_dsim_io *io, uint32_t bit)
{
    uint32_t i;

    if (!exynos_dsim_io_valid(io))
        return false;

    for (i = 0; i < EXYNOS_DSIM_POLL_LIMIT; ++i) {
        if (exynos_dsim_transport_error(io))
            return false;
        if (io->read32(io->context, EXYNOS_DSIM_FIFOCTRL) & bit)
            return !exynos_dsim_transport_error(io);
    }
    return false;
}

static inline bool
exynos_dsim_wait_header_empty(const struct exynos_dsim_io *io)
{
    return exynos_dsim_wait_fifo_bit(io, EXYNOS_DSIM_FIFO_EMPTY_PH);
}

static inline bool
exynos_dsim_wait_payload_empty(const struct exynos_dsim_io *io)
{
    return exynos_dsim_wait_fifo_bit(io, EXYNOS_DSIM_FIFO_EMPTY_PL);
}

/*
 * Samsung Exynos 7885 DSIM packet layout: short packet parameters occupy
 * PKTHDR[23:8]; long packet payload is written little-endian to PAYLOAD
 * in 32-bit words, followed by a header containing the word count.
 * This queues packets only. It never starts or reconfigures the DSIM link.
 */
static inline bool
exynos_dsim_write_dcs_packet(
    const struct exynos_dsim_io *io, uint8_t data_type,
    const uint8_t *payload, size_t payload_length)
{
    uint32_t header;
    size_t i;

    if (!exynos_dsim_io_valid(io) || !payload || payload_length == 0u ||
        exynos_dsim_transport_error(io))
        return false;

    if (data_type == EXYNOS_DSIM_DCS_SHORT_WRITE) {
        if (payload_length != 1u)
            return false;
        if (!exynos_dsim_wait_header_empty(io))
            return false;
        header = ((uint32_t)payload[0] << 8) |
                 EXYNOS_DSIM_DCS_SHORT_WRITE;
    } else if (data_type == EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM) {
        if (payload_length != 2u)
            return false;
        if (!exynos_dsim_wait_header_empty(io))
            return false;
        header = ((uint32_t)payload[1] << 16) |
                 ((uint32_t)payload[0] << 8) |
                 EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM;
    } else if (data_type == EXYNOS_DSIM_DCS_LONG_WRITE) {
        if (payload_length < 2u ||
            payload_length > EXYNOS_DSIM_LONG_WRITE_MAX)
            return false;
        if (!exynos_dsim_wait_payload_empty(io) ||
            !exynos_dsim_wait_header_empty(io))
            return false;

        for (i = 0u; i < payload_length; i += 4u) {
            uint32_t word = 0u;
            size_t j;

            for (j = 0u; j < 4u && i + j < payload_length; ++j)
                word |= (uint32_t)payload[i + j] << (j * 8u);
            io->write32(io->context, EXYNOS_DSIM_PAYLOAD, word);
        }

        header = ((uint32_t)(payload_length & 0xffu) << 8) |
                 ((uint32_t)((payload_length >> 8) & 0xffu) << 16) |
                 EXYNOS_DSIM_DCS_LONG_WRITE;
    } else {
        return false;
    }

    if (exynos_dsim_transport_error(io))
        return false;

    /*
     * Match Samsung's dsim_write_data() ordering: arm packet-go before
     * placing the packet header, then disarm it after the header write.
     * Preserve unrelated CMD_CONFIG bits because the register is shared.
     */
    {
        uint32_t command_config =
            io->read32(io->context, EXYNOS_DSIM_CMD_CONFIG);

        io->write32(io->context, EXYNOS_DSIM_CMD_CONFIG,
                    command_config | EXYNOS_DSIM_PACKET_GO_EN);
        io->write32(io->context, EXYNOS_DSIM_PKTHDR, header);
        io->write32(io->context, EXYNOS_DSIM_CMD_CONFIG,
                    command_config & ~EXYNOS_DSIM_PACKET_GO_EN);
    }

    return !exynos_dsim_transport_error(io);
}

/* Compatibility helper retained for the existing panel table sequencer. */
static inline bool
exynos_dsim_write_dcs_short(
    const struct exynos_dsim_io *io, uint8_t command, uint8_t parameter)
{
    const uint8_t payload[2] = { command, parameter };

    return command != 0u &&
           exynos_dsim_write_dcs_packet(
               io, EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM,
               payload, sizeof(payload));
}

/* Adapter for exynos_dsim_dcs_io.write_packet. */
static inline bool
exynos_dsim_dcs_write_packet(void *context, uint8_t data_type,
                             const uint8_t *payload,
                             size_t payload_length)
{
    return exynos_dsim_write_dcs_packet(
        (const struct exynos_dsim_io *)context, data_type,
        payload, payload_length);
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
