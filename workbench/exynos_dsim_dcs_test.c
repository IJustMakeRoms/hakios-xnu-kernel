#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_dsim_dcs.h"
#include "../drivers/board/exynos_dsim_transport.h"

struct fake_dsim {
    unsigned int calls;
    uint8_t type;
    uint8_t bytes[8];
    size_t length;
    bool fail;
};

static bool fake_write(void *context, uint8_t type,
                       const uint8_t *payload, size_t length)
{
    struct fake_dsim *fake = context;
    size_t i;

    fake->calls++;
    fake->type = type;
    fake->length = length;
    for (i = 0; i < length && i < sizeof(fake->bytes); ++i)
        fake->bytes[i] = payload[i];
    return !fake->fail;
}

static struct exynos_display_readout_authority ready_readout(void)
{
    static const struct exynos_display_power_session power = { true };
    static const struct exynos_display_clock_session clocks = {
        EXYNOS_DISPLAY_CLK_REQUIRED, true
    };
    static const struct exynos_dphy_session dphy = { true, true, true };
    struct exynos_display_readout_authority authority = {
        true, true, &power, &clocks, &dphy
    };
    return authority;
}

static struct exynos_display_readout_snapshot ready_snapshot(void)
{
    struct exynos_display_readout_snapshot snapshot = { 0 };
    snapshot.dsim_pll_stable = true;
    snapshot.dphy_clock_stop_state = true;
    snapshot.dphy_data_stop_state = 0x0fu;
    return snapshot;
}

static void packet_types_follow_payload_length(void)
{
    struct fake_dsim fake = { 0 };
    const struct exynos_dsim_dcs_io io = { &fake, fake_write };
    struct exynos_display_readout_authority readout = ready_readout();
    struct exynos_display_readout_snapshot snapshot = ready_snapshot();
    const struct exynos_dsim_dcs_authority authority = {
        true, true, &readout, &snapshot
    };
    const uint8_t one[] = { 0x11 };
    const uint8_t two[] = { 0xB0, 0x05 };
    const uint8_t many[] = { 0xB0, 0x01, 0x02 };

    assert(exynos_dsim_dcs_write(&io, &authority, one, sizeof(one)) == 0);
    assert(fake.type == EXYNOS_DSIM_DT_DCS_SHORT_WRITE);
    assert(fake.length == 1u && fake.bytes[0] == 0x11u);

    assert(exynos_dsim_dcs_write(&io, &authority, two, sizeof(two)) == 0);
    assert(fake.type == EXYNOS_DSIM_DT_DCS_SHORT_WRITE_PARAM);
    assert(fake.length == 2u && fake.bytes[1] == 0x05u);

    assert(exynos_dsim_dcs_write(&io, &authority, many, sizeof(many)) == 0);
    assert(fake.type == EXYNOS_DSIM_DT_DCS_LONG_WRITE);
    assert(fake.length == 3u && fake.bytes[2] == 0x02u);
    assert(fake.calls == 3u);
}

static void unsafe_or_unknown_link_state_blocks_writes(void)
{
    struct fake_dsim fake = { 0 };
    const struct exynos_dsim_dcs_io io = { &fake, fake_write };
    struct exynos_display_readout_authority readout = ready_readout();
    struct exynos_display_readout_snapshot snapshot = ready_snapshot();
    struct exynos_dsim_dcs_authority authority = {
        true, true, &readout, &snapshot
    };
    const uint8_t cmd[] = { 0x11 };

    snapshot.dphy_data_stop_state = 0x07u;
    assert(exynos_dsim_dcs_write(&io, &authority, cmd, sizeof(cmd)) ==
           EXYNOS_DSIM_DCS_LINK_NOT_READY);
    assert(fake.calls == 0u);

    snapshot = ready_snapshot();
    authority.register_ownership_confirmed = false;
    assert(exynos_dsim_dcs_write(&io, &authority, cmd, sizeof(cmd)) ==
           EXYNOS_DSIM_DCS_LINK_NOT_READY);
    assert(fake.calls == 0u);
}

static void invalid_payloads_and_transport_errors_are_reported(void)
{
    struct fake_dsim fake = { 0 };
    const struct exynos_dsim_dcs_io io = { &fake, fake_write };
    struct exynos_display_readout_authority readout = ready_readout();
    struct exynos_display_readout_snapshot snapshot = ready_snapshot();
    const struct exynos_dsim_dcs_authority authority = {
        true, true, &readout, &snapshot
    };
    const uint8_t cmd[] = { 0x11 };
    uint8_t oversized[EXYNOS_DSIM_DCS_MAX_PAYLOAD + 1u] = { 0 };

    assert(exynos_dsim_dcs_write(&io, &authority, NULL, 1u) ==
           EXYNOS_DSIM_DCS_BAD_ARGUMENT);
    assert(exynos_dsim_dcs_write(&io, &authority, cmd, 0u) ==
           EXYNOS_DSIM_DCS_BAD_ARGUMENT);
    assert(exynos_dsim_dcs_write(&io, &authority, oversized,
                                 sizeof(oversized)) ==
           EXYNOS_DSIM_DCS_BAD_ARGUMENT);
    assert(fake.calls == 0u);

    fake.fail = true;
    assert(exynos_dsim_dcs_write(&io, &authority, cmd, sizeof(cmd)) ==
           EXYNOS_DSIM_DCS_WRITE_FAILED);
    assert(fake.calls == 1u);
}


struct fake_dsim_registers {
    uint32_t intsrc;
    uint32_t fifoctrl;
    uint32_t last_offset;
    uint32_t last_value;
    unsigned int writes;
    unsigned int payload_writes;
    uint32_t last_payload;
    uint32_t command_config;
    uint32_t offsets[64];
    uint32_t values[64];
};

static uint32_t fake_read32(void *context, uint32_t offset)
{
    struct fake_dsim_registers *regs = context;

    if (offset == EXYNOS_DSIM_INTSRC)
        return regs->intsrc;
    if (offset == EXYNOS_DSIM_FIFOCTRL)
        return regs->fifoctrl;
    if (offset == EXYNOS_DSIM_CMD_CONFIG)
        return regs->command_config;
    return 0u;
}

static void fake_write32(void *context, uint32_t offset, uint32_t value)
{
    struct fake_dsim_registers *regs = context;

    regs->last_offset = offset;
    regs->last_value = value;
    if (regs->writes < 64u) {
        regs->offsets[regs->writes] = offset;
        regs->values[regs->writes] = value;
    }
    regs->writes++;
    if (offset == EXYNOS_DSIM_CMD_CONFIG)
        regs->command_config = value;
    if (offset == EXYNOS_DSIM_PAYLOAD) {
        regs->payload_writes++;
        regs->last_payload = value;
    }
}

static void register_transport_adapter_encodes_only_supported_packet(void)
{
    struct fake_dsim_registers regs = {
        0u, EXYNOS_DSIM_FIFO_EMPTY_PH | EXYNOS_DSIM_FIFO_EMPTY_PL,
        0u, 0u, 0u, 0u, 0u
    };
    const struct exynos_dsim_io transport = {
        &regs, fake_read32, fake_write32
    };
    const struct exynos_dsim_dcs_io dcs = {
        (void *)&transport, exynos_dsim_dcs_write_packet
    };
    struct exynos_display_readout_authority readout = ready_readout();
    struct exynos_display_readout_snapshot snapshot = ready_snapshot();
    const struct exynos_dsim_dcs_authority authority = {
        true, true, &readout, &snapshot
    };
    const uint8_t short_with_parameter[] = { 0xB0u, 0x05u };
    const uint8_t command_only[] = { 0x11u };
    const uint8_t long_payload[] = { 0xB0u, 0x01u, 0x02u, 0x03u, 0x04u };
    const uint8_t oversized[EXYNOS_DSIM_LONG_WRITE_MAX + 1u] = { 0u };

    assert(exynos_dsim_dcs_write(&dcs, &authority,
                                 short_with_parameter,
                                 sizeof(short_with_parameter)) ==
           EXYNOS_DSIM_DCS_OK);
    assert(regs.writes == 3u);
    assert(regs.offsets[0] == EXYNOS_DSIM_CMD_CONFIG);
    assert((regs.values[0] & EXYNOS_DSIM_PACKET_GO_EN) != 0u);
    assert(regs.offsets[1] == EXYNOS_DSIM_PKTHDR);
    assert(regs.offsets[2] == EXYNOS_DSIM_CMD_CONFIG);
    assert((regs.values[2] & EXYNOS_DSIM_PACKET_GO_EN) == 0u);
    assert(regs.last_offset == EXYNOS_DSIM_CMD_CONFIG);
    assert(regs.last_value == (((uint32_t)0x05u << 16) |
                               ((uint32_t)0xB0u << 8) |
                               EXYNOS_DSIM_DCS_SHORT_WRITE_PARAM));

    assert(exynos_dsim_dcs_write(&dcs, &authority, command_only,
                                 sizeof(command_only)) ==
           EXYNOS_DSIM_DCS_OK);
    assert(regs.offsets[4] == EXYNOS_DSIM_PKTHDR);
    assert(regs.last_value == (((uint32_t)0x11u << 8) |
                               EXYNOS_DSIM_DCS_SHORT_WRITE));

    assert(exynos_dsim_dcs_write(&dcs, &authority, long_payload,
                                 sizeof(long_payload)) ==
           EXYNOS_DSIM_DCS_OK);
    assert(regs.payload_writes == 2u);
    assert(regs.last_payload == 0x00000403u);
    assert(regs.offsets[7] == EXYNOS_DSIM_PKTHDR);
    assert(regs.last_value == (((uint32_t)5u << 8) |
                               EXYNOS_DSIM_DCS_LONG_WRITE));
    assert(exynos_dsim_dcs_write(&dcs, &authority, oversized,
                                 sizeof(oversized)) ==
           EXYNOS_DSIM_DCS_WRITE_FAILED);

    regs.intsrc = EXYNOS_DSIM_INT_BTA_TIMEOUT;
    assert(exynos_dsim_dcs_write(&dcs, &authority,
                                 short_with_parameter,
                                 sizeof(short_with_parameter)) ==
           EXYNOS_DSIM_DCS_WRITE_FAILED);
    assert(regs.last_offset == EXYNOS_DSIM_CMD_CONFIG);
    assert((regs.command_config & EXYNOS_DSIM_PACKET_GO_EN) == 0u);
}

int main(void)
{
    packet_types_follow_payload_length();
    unsafe_or_unknown_link_state_blocks_writes();
    invalid_payloads_and_transport_errors_are_reported();
    register_transport_adapter_encodes_only_supported_packet();
    puts("SM-T510 DSIM DCS transport: 4 scenarios passed");
    return 0;
}
