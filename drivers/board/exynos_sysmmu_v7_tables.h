/*
 * Exynos SYSMMU v7 two-level page-table manager.
 *
 * Page-table layout and PTE flags follow Samsung's Exynos 7885/7904 driver.
 * All edits must be serialized by the caller. Allocation is process-context
 * only because IOBufferMemoryDescriptor may wait for wired physical memory.
 */
#ifndef HAKIOS_EXYNOS_SYSMMU_V7_TABLES_H
#define HAKIOS_EXYNOS_SYSMMU_V7_TABLES_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "exynos_dma_memory.h"
#include "exynos_sysmmu_v7_pagetable.h"

#define EXYNOS_SYSMMU_V7_L1_SIZE \
    (EXYNOS_SYSMMU_L1_ENTRIES * sizeof(exynos_sysmmu_pte_t))
#define EXYNOS_SYSMMU_V7_L2_COUNT EXYNOS_SYSMMU_L1_ENTRIES

typedef void (*exynos_sysmmu_cache_clean_fn)(void *address, size_t length);

struct exynos_sysmmu_v7_tables {
    void *l1_handle;
    exynos_sysmmu_pte_t *l1;
    uint64_t l1_physical;
    void *l2_handle[EXYNOS_SYSMMU_V7_L2_COUNT];
    exynos_sysmmu_pte_t *l2[EXYNOS_SYSMMU_V7_L2_COUNT];
    uint16_t l2_used[EXYNOS_SYSMMU_V7_L2_COUNT];
    exynos_sysmmu_cache_clean_fn clean;
};

static inline bool
exynos_sysmmu_v7_tables_init(struct exynos_sysmmu_v7_tables *tables,
    exynos_sysmmu_cache_clean_fn clean)
{
    void *virtual_address = NULL;
    uint64_t physical = 0;

    if (tables == NULL || clean == NULL)
        return false;

    for (uint32_t i = 0; i < EXYNOS_SYSMMU_V7_L2_COUNT; ++i) {
        tables->l2_handle[i] = NULL;
        tables->l2[i] = NULL;
        tables->l2_used[i] = 0;
    }
    tables->l1_handle = NULL;
    tables->l1 = NULL;
    tables->l1_physical = 0;
    tables->clean = clean;

    tables->l1_handle = hakios_exynos_dma_alloc(EXYNOS_SYSMMU_V7_L1_SIZE,
        EXYNOS_SYSMMU_V7_L1_SIZE, &physical, &virtual_address);
    if (tables->l1_handle == NULL)
        return false;

    tables->l1 = (exynos_sysmmu_pte_t *)virtual_address;
    tables->l1_physical = physical;
    clean(tables->l1, EXYNOS_SYSMMU_V7_L1_SIZE);
    return true;
}

/* Map one 4 KiB page. Caller serializes map/unmap and owns the SYSMMU state. */
static inline bool
exynos_sysmmu_v7_map_page(struct exynos_sysmmu_v7_tables *tables,
    uint32_t iova, uint64_t physical, bool shareable)
{
    uint32_t l1_index;
    uint32_t l2_index;
    uint64_t l2_physical = 0;
    void *l2_virtual = NULL;
    exynos_sysmmu_pte_t entry;

    if (tables == NULL || tables->l1 == NULL || tables->clean == NULL ||
        (iova & (EXYNOS_SYSMMU_SMALL_PAGE_SIZE - 1u)) != 0 ||
        (physical & (EXYNOS_SYSMMU_SMALL_PAGE_SIZE - 1u)) != 0 ||
        !exynos_sysmmu_phys_encodable(physical))
        return false;

    l1_index = EXYNOS_SYSMMU_L1_INDEX(iova);
    l2_index = EXYNOS_SYSMMU_L2_INDEX(iova);
    if (l1_index >= EXYNOS_SYSMMU_V7_L2_COUNT)
        return false;

    if (tables->l2[l1_index] == NULL) {
        void *handle = hakios_exynos_dma_alloc(EXYNOS_SYSMMU_L2_TABLE_SIZE,
            EXYNOS_SYSMMU_L2_TABLE_SIZE, &l2_physical, &l2_virtual);
        if (handle == NULL)
            return false;
        if (!exynos_sysmmu_make_l1_table(l2_physical, &entry)) {
            hakios_exynos_dma_free(handle);
            return false;
        }
        tables->l2_handle[l1_index] = handle;
        tables->l2[l1_index] = (exynos_sysmmu_pte_t *)l2_virtual;
        tables->l2_used[l1_index] = 0;
        tables->l1[l1_index] = entry;
        tables->clean(tables->l2[l1_index], EXYNOS_SYSMMU_L2_TABLE_SIZE);
        tables->clean(&tables->l1[l1_index], sizeof(tables->l1[l1_index]));
    }

    if (tables->l2[l1_index][l2_index] != 0)
        return false;
    if (!exynos_sysmmu_make_l2_small_page(physical, &entry))
        return false;
    if (shareable)
        entry |= EXYNOS_SYSMMU_L2_SHAREABLE;

    tables->l2[l1_index][l2_index] = entry;
    ++tables->l2_used[l1_index];
    tables->clean(&tables->l2[l1_index][l2_index], sizeof(entry));
    return true;
}

/* Remove one 4 KiB mapping; empty second-level tables are released. */
static inline bool
exynos_sysmmu_v7_unmap_page(struct exynos_sysmmu_v7_tables *tables,
    uint32_t iova)
{
    uint32_t l1_index;
    uint32_t l2_index;

    if (tables == NULL || tables->l1 == NULL ||
        (iova & (EXYNOS_SYSMMU_SMALL_PAGE_SIZE - 1u)) != 0)
        return false;

    l1_index = EXYNOS_SYSMMU_L1_INDEX(iova);
    l2_index = EXYNOS_SYSMMU_L2_INDEX(iova);
    if (l1_index >= EXYNOS_SYSMMU_V7_L2_COUNT ||
        tables->l2[l1_index] == NULL ||
        tables->l2[l1_index][l2_index] == 0)
        return false;

    tables->l2[l1_index][l2_index] = 0;
    --tables->l2_used[l1_index];
    tables->clean(&tables->l2[l1_index][l2_index],
        sizeof(tables->l2[l1_index][l2_index]));

    if (tables->l2_used[l1_index] == 0) {
        tables->l1[l1_index] = 0;
        tables->clean(&tables->l1[l1_index], sizeof(tables->l1[l1_index]));
        hakios_exynos_dma_free(tables->l2_handle[l1_index]);
        tables->l2_handle[l1_index] = NULL;
        tables->l2[l1_index] = NULL;
    }
    return true;
}

/* Destroy only after the SYSMMU has been blocked and detached from this table. */
static inline void
exynos_sysmmu_v7_tables_destroy(struct exynos_sysmmu_v7_tables *tables)
{
    if (tables == NULL)
        return;

    for (uint32_t i = 0; i < EXYNOS_SYSMMU_V7_L2_COUNT; ++i) {
        if (tables->l2_handle[i] != NULL) {
            hakios_exynos_dma_free(tables->l2_handle[i]);
            tables->l2_handle[i] = NULL;
            tables->l2[i] = NULL;
            tables->l2_used[i] = 0;
        }
    }
    if (tables->l1_handle != NULL) {
        hakios_exynos_dma_free(tables->l1_handle);
        tables->l1_handle = NULL;
        tables->l1 = NULL;
        tables->l1_physical = 0;
    }
}

#endif /* HAKIOS_EXYNOS_SYSMMU_V7_TABLES_H */
