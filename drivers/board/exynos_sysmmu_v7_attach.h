/*
 * Exynos SYSMMU v7 page-table base staging.
 *
 * Samsung's Exynos 7885/7904 driver writes (physical_page_table / 4096)
 * to PT_BASE_PPN, then invalidates the TLB. This helper deliberately leaves
 * the controller BLOCKED/DISABLED: DPU port routing, secure-world ownership,
 * and TLB-port policy must be established before enabling translation.
 */
#ifndef HAKIOS_EXYNOS_SYSMMU_V7_ATTACH_H
#define HAKIOS_EXYNOS_SYSMMU_V7_ATTACH_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_sysmmu_v7.h"
#include "exynos_sysmmu_v7_tables.h"

#define EXYNOS_SYSMMU_V7_PAGE_SHIFT 12u
#define EXYNOS_SYSMMU_V7_PAGE_SIZE (1u << EXYNOS_SYSMMU_V7_PAGE_SHIFT)
#define EXYNOS_SYSMMU_V7_CFG_DMA_COHERENT (1u << 24)
#define EXYNOS_SYSMMU_V7_CFG_FIRST_LEVEL_CACHE (1u << 20)

/*
 * Stage an L1 table while translation is disabled. Returns false on any
 * invalid base or if the controller cannot be safely blocked. Does not enable
 * the SYSMMU and does not claim the DPU stream is attached.
 */
static inline bool
exynos_sysmmu_v7_stage_page_table(
    const struct exynos_sysmmu_v7_io *io,
    const struct exynos_sysmmu_v7_tables *tables)
{
    uint32_t cfg;

    if (!exynos_sysmmu_v7_io_valid(io) || tables == NULL ||
        tables->l1 == NULL || tables->l1_handle == NULL ||
        (tables->l1_physical & (EXYNOS_SYSMMU_V7_L1_SIZE - 1u)) != 0u ||
        tables->l1_physical >= (1ULL << 36) ||
        (tables->l1_physical >> EXYNOS_SYSMMU_V7_PAGE_SHIFT) > UINT32_MAX)
        return false;

    /* BLOCK first and leave the unit disabled while its base is changed. */
    if (!exynos_sysmmu_v7_control(io, false))
        return false;

    cfg = io->read32(io->context, EXYNOS_SYSMMU_V7_CFG);
    cfg &= ~EXYNOS_SYSMMU_V7_CFG_MASK;
    cfg |= EXYNOS_SYSMMU_V7_CFG_DMA_COHERENT |
           EXYNOS_SYSMMU_V7_CFG_FIRST_LEVEL_CACHE;
    io->write32(io->context, EXYNOS_SYSMMU_V7_CFG, cfg);

    io->write32(io->context, EXYNOS_SYSMMU_V7_PT_BASE_PPN,
        (uint32_t)(tables->l1_physical >> EXYNOS_SYSMMU_V7_PAGE_SHIFT));

    return exynos_sysmmu_v7_tlb_invalidate_all(io);
}


/*
 * Update a translation while the controller is already configured. The
 * caller must serialize these operations against other map/unmap calls and
 * must ensure the SYSMMU is attached to this exact table.
 */
static inline bool
exynos_sysmmu_v7_map_page_live(
    const struct exynos_sysmmu_v7_io *io,
    struct exynos_sysmmu_v7_tables *tables,
    uint32_t iova, uint64_t physical, bool shareable)
{
    if (!exynos_sysmmu_v7_io_valid(io) ||
        !exynos_sysmmu_v7_map_page(tables, iova, physical, shareable))
        return false;

    __sync_synchronize();
    return exynos_sysmmu_v7_tlb_invalidate_all(io);
}

static inline bool
exynos_sysmmu_v7_unmap_page_live(
    const struct exynos_sysmmu_v7_io *io,
    struct exynos_sysmmu_v7_tables *tables,
    uint32_t iova)
{
    if (!exynos_sysmmu_v7_io_valid(io) ||
        !exynos_sysmmu_v7_unmap_page(tables, iova))
        return false;

    __sync_synchronize();
    return exynos_sysmmu_v7_tlb_invalidate_all(io);
}

#endif /* HAKIOS_EXYNOS_SYSMMU_V7_ATTACH_H */
