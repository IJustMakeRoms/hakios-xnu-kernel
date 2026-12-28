/*
 * A small, injectable interface for acquiring the SM-T510's Exynos display
 * clocks. This file contains no register writes and has no built-in provider.
 *
 * The eventual SoC clock adapter must use reference-counted operations: these
 * clocks share the DISPAUD bus with other clients, including ABOX audio.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_CLOCK_PROVIDER_H
#define HAKIOS_EXYNOS_DISPLAY_CLOCK_PROVIDER_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_clocks.h"

#define EXYNOS_DISPLAY_CLOCK_ACQUIRE_OK             0
#define EXYNOS_DISPLAY_CLOCK_ACQUIRE_BAD_ARGUMENT  -1
#define EXYNOS_DISPLAY_CLOCK_ACQUIRE_BUSY          -2
#define EXYNOS_DISPLAY_CLOCK_ACQUIRE_FAILED       -3

struct exynos_display_clock_provider {
    void *context;
    bool (*acquire)(void *context, uint32_t clock_id);
    void (*release)(void *context, uint32_t clock_id);
};

struct exynos_display_clock_session {
    uint32_t acquired_mask;
    bool active;
};

/*
 * Explicit order:
 * 1. DISPAUD bus
 * 2. DPU SMMU
 * 3. DPU DPP
 * 4. DPU DMA
 * 5. DECON0
 *
 * The child clocks have the bus mux as their parent in Samsung's clock table.
 * We take an explicit reference to the bus as well, and require SMMU before
 * either DPP or DMA is considered ready.
 */
static inline uint32_t
exynos_display_clock_id_for_index(unsigned int index)
{
    static const uint32_t ids[5] = {
        EXYNOS7885_CLK_DISPAUD_BUS,
        EXYNOS7885_CLK_SMMU_DPU,
        EXYNOS7885_CLK_DPU_DPP,
        EXYNOS7885_CLK_DPU_DMA,
        EXYNOS7885_CLK_DPU_DECON0
    };

    return index < 5u ? ids[index] : 0u;
}

static inline uint32_t
exynos_display_clock_bit_for_index(unsigned int index)
{
    static const uint32_t bits[5] = {
        EXYNOS_DISPLAY_CLK_BUS_READY,
        EXYNOS_DISPLAY_CLK_SMMU_READY,
        EXYNOS_DISPLAY_CLK_DPP_READY,
        EXYNOS_DISPLAY_CLK_DMA_READY,
        EXYNOS_DISPLAY_CLK_DECON_READY
    };

    return index < 5u ? bits[index] : 0u;
}

static inline bool
exynos_display_clock_session_ready(
    const struct exynos_display_clock_session *session)
{
    return session && session->active &&
           exynos_display_clocks_ready(session->acquired_mask);
}

static inline bool
exynos_display_clock_session_empty(
    const struct exynos_display_clock_session *session)
{
    return session && !session->active && session->acquired_mask == 0u;
}

static inline void
exynos_display_clock_session_rollback(
    const struct exynos_display_clock_provider *provider,
    struct exynos_display_clock_session *session)
{
    unsigned int i = 5u;

    while (i != 0u) {
        uint32_t bit;
        uint32_t id;

        --i;
        bit = exynos_display_clock_bit_for_index(i);
        if ((session->acquired_mask & bit) == 0u)
            continue;

        id = exynos_display_clock_id_for_index(i);
        provider->release(provider->context, id);
        session->acquired_mask &= ~bit;
    }

    session->active = false;
}

static inline int
exynos_display_clock_session_acquire(
    const struct exynos_display_clock_provider *provider,
    struct exynos_display_clock_session *session)
{
    unsigned int i;

    if (!provider || !provider->acquire || !provider->release ||
        !session)
        return EXYNOS_DISPLAY_CLOCK_ACQUIRE_BAD_ARGUMENT;

    if (!exynos_display_clock_session_empty(session))
        return EXYNOS_DISPLAY_CLOCK_ACQUIRE_BUSY;

    for (i = 0u; i < 5u; ++i) {
        const uint32_t id = exynos_display_clock_id_for_index(i);
        const uint32_t bit = exynos_display_clock_bit_for_index(i);

        if (!provider->acquire(provider->context, id)) {
            exynos_display_clock_session_rollback(provider, session);
            return EXYNOS_DISPLAY_CLOCK_ACQUIRE_FAILED;
        }

        session->acquired_mask |= bit;
    }

    session->active = exynos_display_clocks_ready(session->acquired_mask);
    if (!session->active) {
        exynos_display_clock_session_rollback(provider, session);
        return EXYNOS_DISPLAY_CLOCK_ACQUIRE_FAILED;
    }

    return EXYNOS_DISPLAY_CLOCK_ACQUIRE_OK;
}

static inline int
exynos_display_clock_session_release(
    const struct exynos_display_clock_provider *provider,
    struct exynos_display_clock_session *session)
{
    if (!provider || !provider->release || !session)
        return EXYNOS_DISPLAY_CLOCK_ACQUIRE_BAD_ARGUMENT;

    if (!session->active ||
        !exynos_display_clocks_ready(session->acquired_mask))
        return EXYNOS_DISPLAY_CLOCK_ACQUIRE_BUSY;

    exynos_display_clock_session_rollback(provider, session);
    return exynos_display_clock_session_empty(session) ?
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_OK :
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_FAILED;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_CLOCK_PROVIDER_H */
