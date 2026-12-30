/*
 * Exynos 7885/7904 SYSMMU v7 two-level page-table format.
 *
 * Entry layout and address encoding are ported from Samsung's
 * exynos-iommu.h, gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * deprecated/android-4.4-p (GPL-2.0).
 *
 * This header encodes and validates entries only. It deliberately does not
 * allocate tables, publish them to hardware, or perform IOVA allocation.
 */
#ifndef HAKIOS_EXYNOS_SYSMMU_V7_PAGETABLE_H
#define HAKIOS_EXYNOS_SYSMMU_V7_PAGETABLE_H

#include <stdbool.h>
#include <stdint.h>

typedef uint32_t exynos_sysmmu_iova_t;
typedef uint32_t exynos_sysmmu_pte_t;

#define EXYNOS_SYSMMU_SECTION_SHIFT 20u
#define EXYNOS_SYSMMU_LARGE_PAGE_SHIFT 16u
#define EXYNOS_SYSMMU_SMALL_PAGE_SHIFT 12u
#define EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT 4u

#define EXYNOS_SYSMMU_SECTION_SIZE (1u << EXYNOS_SYSMMU_SECTION_SHIFT)
#define EXYNOS_SYSMMU_LARGE_PAGE_SIZE (1u << EXYNOS_SYSMMU_LARGE_PAGE_SHIFT)
#define EXYNOS_SYSMMU_SMALL_PAGE_SIZE (1u << EXYNOS_SYSMMU_SMALL_PAGE_SHIFT)

#define EXYNOS_SYSMMU_L1_ENTRIES 4096u
#define EXYNOS_SYSMMU_L2_ENTRIES 256u
#define EXYNOS_SYSMMU_L2_TABLE_SIZE 1024u

#define EXYNOS_SYSMMU_L1_SECTION_FLAG 2u
#define EXYNOS_SYSMMU_L1_L2TABLE_FLAG 1u
#define EXYNOS_SYSMMU_L2_LARGE_PAGE_FLAG 1u
#define EXYNOS_SYSMMU_L2_SMALL_PAGE_FLAG 2u

#define EXYNOS_SYSMMU_L1_SHAREABLE (1u << 6)
#define EXYNOS_SYSMMU_L2_SHAREABLE (1u << 4)
#define EXYNOS_SYSMMU_L2_PFNMAP (1u << 5)

#define EXYNOS_SYSMMU_L1_INDEX(iova) \
    ((uint32_t)(iova) >> EXYNOS_SYSMMU_SECTION_SHIFT)
#define EXYNOS_SYSMMU_L2_INDEX(iova) \
    (((uint32_t)(iova) >> EXYNOS_SYSMMU_SMALL_PAGE_SHIFT) & 0xFFu)

static inline bool
exynos_sysmmu_phys_encodable(uint64_t physical)
{
    /* PTE stores PA >> 4 in 32 bits, yielding a 36-bit physical address. */
    return physical < (1ULL << 36) &&
           (physical & 0xFu) == 0u;
}

static inline bool
exynos_sysmmu_make_l1_section(
    uint64_t physical, exynos_sysmmu_pte_t *entry)
{
    if (!entry || !exynos_sysmmu_phys_encodable(physical) ||
        (physical & (EXYNOS_SYSMMU_SECTION_SIZE - 1u)) != 0u)
        return false;

    *entry = (exynos_sysmmu_pte_t)(physical >> EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT) |
             EXYNOS_SYSMMU_L1_SECTION_FLAG;
    return true;
}

static inline bool
exynos_sysmmu_make_l1_table(
    uint64_t physical, exynos_sysmmu_pte_t *entry)
{
    if (!entry || !exynos_sysmmu_phys_encodable(physical) ||
        (physical & (EXYNOS_SYSMMU_L2_TABLE_SIZE - 1u)) != 0u)
        return false;

    *entry = (exynos_sysmmu_pte_t)(physical >> EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT) |
             EXYNOS_SYSMMU_L1_L2TABLE_FLAG;
    return true;
}

static inline bool
exynos_sysmmu_make_l2_small_page(
    uint64_t physical, exynos_sysmmu_pte_t *entry)
{
    if (!entry || !exynos_sysmmu_phys_encodable(physical) ||
        (physical & (EXYNOS_SYSMMU_SMALL_PAGE_SIZE - 1u)) != 0u)
        return false;

    *entry = (exynos_sysmmu_pte_t)(physical >> EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT) |
             EXYNOS_SYSMMU_L2_SMALL_PAGE_FLAG;
    return true;
}

static inline bool
exynos_sysmmu_l1_table_physical(
    exynos_sysmmu_pte_t entry, uint64_t *physical)
{
    if (!physical || (entry & 7u) != EXYNOS_SYSMMU_L1_L2TABLE_FLAG)
        return false;

    *physical = (uint64_t)(entry & ~0x3Fu) <<
                EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT;
    return true;
}

static inline bool
exynos_sysmmu_l2_small_page_physical(
    exynos_sysmmu_pte_t entry, uint64_t *physical)
{
    if (!physical || (entry & 3u) != EXYNOS_SYSMMU_L2_SMALL_PAGE_FLAG)
        return false;

    *physical = (uint64_t)(entry & ~0xFFu) <<
                EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT;
    return true;
}

static inline bool
exynos_sysmmu_make_l2_large_page(
    uint64_t physical, exynos_sysmmu_pte_t *entry)
{
    if (!entry || !exynos_sysmmu_phys_encodable(physical) ||
        (physical & (EXYNOS_SYSMMU_LARGE_PAGE_SIZE - 1u)) != 0u)
        return false;

    *entry = (exynos_sysmmu_pte_t)(physical >> EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT) |
             EXYNOS_SYSMMU_L2_LARGE_PAGE_FLAG;
    return true;
}

static inline bool
exynos_sysmmu_l2_large_page_physical(
    exynos_sysmmu_pte_t entry, uint64_t *physical)
{
    if (!physical || (entry & 3u) != EXYNOS_SYSMMU_L2_LARGE_PAGE_FLAG)
        return false;

    *physical = (uint64_t)(entry & ~0xFFFu) <<
                EXYNOS_SYSMMU_PTE_ADDRESS_SHIFT;
    return true;
}

#endif /* HAKIOS_EXYNOS_SYSMMU_V7_PAGETABLE_H */
