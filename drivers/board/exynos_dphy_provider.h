/*
 * Exynos 7885 MIPI D-PHY lease interface for DSIM0 on the SM-T510.
 *
 * The vendor binds samsung,mipi-phy-dsim to a shared M4S4 PHY, isolation
 * offset 0x678, PHY index 0. phy_init() detects a bootloader-left isolation
 * bypass and marks INIT_DONE; the subsequent power_on() preserves that state
 * rather than resetting a running firmware PHY.
 *
 * All electrical operations belong to the injected PHY provider. This file
 * contains no MMIO writes, reset toggles, isolation changes or delays.
 */
#ifndef HAKIOS_EXYNOS_DPHY_PROVIDER_H
#define HAKIOS_EXYNOS_DPHY_PROVIDER_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS7904_DPHY0_INDEX              0u
#define EXYNOS7904_DPHY0_ISOLATION_OFFSET   0x678u
#define EXYNOS7904_DPHY0_ISOLATION_BYPASS   (1u << 0)
#define EXYNOS7904_DPHY0_OWNER_DSI          0u
#define EXYNOS7904_DPHY0_IS_SHARED_M4S4     1u

#define EXYNOS_DPHY_LEASE_OK                0
#define EXYNOS_DPHY_LEASE_BAD_ARGUMENT     -1
#define EXYNOS_DPHY_LEASE_BUSY             -2
#define EXYNOS_DPHY_LEASE_FAILED           -3

struct exynos_dphy_provider {
    void *context;
    bool (*init)(void *context, uint32_t phy_index,
                 bool *firmware_phy_already_initialised);
    bool (*power_on)(void *context, uint32_t phy_index);
    bool (*power_off)(void *context, uint32_t phy_index);
    void (*exit)(void *context, uint32_t phy_index);
};

struct exynos_dphy_session {
    bool prepared;
    bool active;
    bool firmware_phy_already_initialised;
};

static inline bool
exynos_dphy_session_ready(const struct exynos_dphy_session *session)
{
    return session && session->prepared && session->active;
}

static inline int
exynos_dphy_session_acquire(
    const struct exynos_dphy_provider *provider,
    struct exynos_dphy_session *session)
{
    bool firmware_initialised = false;

    if (!provider || !provider->init || !provider->power_on ||
        !provider->power_off || !provider->exit || !session)
        return EXYNOS_DPHY_LEASE_BAD_ARGUMENT;

    if (session->prepared || session->active ||
        session->firmware_phy_already_initialised)
        return EXYNOS_DPHY_LEASE_BUSY;

    if (!provider->init(provider->context, EXYNOS7904_DPHY0_INDEX,
                        &firmware_initialised))
        return EXYNOS_DPHY_LEASE_FAILED;

    session->prepared = true;
    session->firmware_phy_already_initialised = firmware_initialised;

    if (!provider->power_on(provider->context, EXYNOS7904_DPHY0_INDEX)) {
        provider->exit(provider->context, EXYNOS7904_DPHY0_INDEX);
        session->prepared = false;
        session->firmware_phy_already_initialised = false;
        return EXYNOS_DPHY_LEASE_FAILED;
    }

    session->active = true;
    return EXYNOS_DPHY_LEASE_OK;
}

static inline int
exynos_dphy_session_release(
    const struct exynos_dphy_provider *provider,
    struct exynos_dphy_session *session)
{
    if (!provider || !provider->power_off || !provider->exit || !session)
        return EXYNOS_DPHY_LEASE_BAD_ARGUMENT;

    if (!exynos_dphy_session_ready(session))
        return EXYNOS_DPHY_LEASE_BUSY;

    if (!provider->power_off(provider->context, EXYNOS7904_DPHY0_INDEX))
        return EXYNOS_DPHY_LEASE_FAILED;

    provider->exit(provider->context, EXYNOS7904_DPHY0_INDEX);
    session->prepared = false;
    session->active = false;
    session->firmware_phy_already_initialised = false;
    return EXYNOS_DPHY_LEASE_OK;
}

#endif /* HAKIOS_EXYNOS_DPHY_PROVIDER_H */
