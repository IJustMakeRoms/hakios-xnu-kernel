/*
 * Exynos 7885 DISPAUD power-domain description for the SM-T510.
 *
 * Values are transcribed from the vendor PMUCAL sequence. This is metadata
 * and pure validation only: this header performs no MMIO and does not power
 * the domain up or down.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_POWER_H
#define HAKIOS_EXYNOS_DISPLAY_POWER_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS7904_PMU_SYSTEM_BASE                  0x11C80000u
#define EXYNOS7904_DISPAUD_CONFIGURATION_OFFSET     0x4020u
#define EXYNOS7904_DISPAUD_STATUS_OFFSET             0x4024u
#define EXYNOS7904_DISPAUD_STATUS_MASK               0x0Fu
#define EXYNOS7904_DISPAUD_POWERED_VALUE             0x0Fu

/*
 * DISPAUD is shared by DPU and ABOX/audio devices in the vendor DTS.
 * A display driver must never power this domain down as part of its own
 * shutdown path: doing so could interrupt audio or another domain client.
 */
#define EXYNOS7904_DISPAUD_SHARED_WITH_ABOX          1u
#define EXYNOS7904_DISPLAY_MAY_POWER_OFF_DISPAUD     0u

struct exynos_dispaud_power_descriptor {
    uint32_t pmu_base;
    uint32_t configuration_offset;
    uint32_t status_offset;
    uint32_t status_mask;
    uint32_t powered_value;
};

static inline bool
exynos_dispaud_power_descriptor_valid(
    const struct exynos_dispaud_power_descriptor *desc)
{
    if (!desc || desc->pmu_base != EXYNOS7904_PMU_SYSTEM_BASE)
        return false;
    if ((desc->configuration_offset & 3u) != 0 ||
        (desc->status_offset & 3u) != 0)
        return false;
    if (desc->configuration_offset !=
        EXYNOS7904_DISPAUD_CONFIGURATION_OFFSET ||
        desc->status_offset != EXYNOS7904_DISPAUD_STATUS_OFFSET)
        return false;
    if (desc->status_mask != EXYNOS7904_DISPAUD_STATUS_MASK ||
        desc->powered_value != EXYNOS7904_DISPAUD_POWERED_VALUE)
        return false;
    return true;
}

static inline bool
exynos_dispaud_status_is_powered(uint32_t status)
{
    return (status & EXYNOS7904_DISPAUD_STATUS_MASK) ==
           EXYNOS7904_DISPAUD_POWERED_VALUE;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_POWER_H */
