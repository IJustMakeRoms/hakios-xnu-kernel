/*
 * Fail-closed gate for the first real Exynos display register access.
 *
 * All fields are facts the future driver must establish independently.
 * This helper does not perform the checks itself and performs no hardware I/O.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_STARTUP_H
#define HAKIOS_EXYNOS_DISPLAY_STARTUP_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_power_provider.h"
#include "exynos_display_clock_provider.h"
#include "exynos_dphy_provider.h"
#include "exynos_display_mode.h"
#include "exynos_sysmmu_v7_session.h"

struct exynos_display_startup_state {
    bool matching_board;
    bool framebuffer_handover_valid;
    bool register_ownership_confirmed;
    bool mmio_mapped;
    const struct exynos_display_power_session *power_session;
    const struct exynos_sysmmu_v7_session *sysmmu_session;
    const struct exynos_display_clock_session *clock_session;
    const struct exynos_dphy_session *dphy_session;
    uint64_t framebuffer_address;
    uint64_t framebuffer_length;
    uint32_t framebuffer_stride;
};

static inline bool
exynos_display_startup_may_program(
    const struct exynos_display_startup_state *state)
{
    if (!state || !state->matching_board ||
        !state->framebuffer_handover_valid ||
        !state->register_ownership_confirmed ||
        !state->mmio_mapped ||
        !exynos_display_power_session_ready(state->power_session) ||
        !exynos_sysmmu_v7_session_ready(state->sysmmu_session))
        return false;

    if (!exynos_display_clock_session_ready(state->clock_session))
        return false;
    if (!exynos_dphy_session_ready(state->dphy_session))
        return false;

    return exynos_hx8279d_framebuffer_valid(
        state->framebuffer_address,
        state->framebuffer_length,
        state->framebuffer_stride);
}

#endif /* HAKIOS_EXYNOS_DISPLAY_STARTUP_H */
