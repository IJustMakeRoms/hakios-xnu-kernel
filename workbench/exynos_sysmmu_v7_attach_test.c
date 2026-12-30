#define _POSIX_C_SOURCE 200112L
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../drivers/board/exynos_sysmmu_v7_attach.h"
#include "../drivers/board/exynos_sysmmu_v7_session.h"

static uint64_t next_phys = 0x10000000u;

void *hakios_exynos_dma_alloc(uint64_t size, uint64_t alignment,
    uint64_t *physical, void **virtual_address)
{
    void *p = NULL;
    if (posix_memalign(&p, (size_t)alignment, (size_t)size) != 0)
        return NULL;
    memset(p, 0, (size_t)size);
    next_phys = (next_phys + alignment - 1u) & ~(alignment - 1u);
    *physical = next_phys;
    next_phys += size;
    *virtual_address = p;
    return p;
}

void hakios_exynos_dma_free(void *handle) { free(handle); }

static void clean(void *address, size_t length)
{
    (void)address;
    (void)length;
}

struct fake_sysmmu {
    uint32_t regs[64];
    unsigned writes;
};

static uint32_t read32(void *context, uint32_t offset)
{
    struct fake_sysmmu *mmu = context;
    if (offset == EXYNOS_SYSMMU_V7_STATUS)
        return 1u; /* BLOCK completed */
    return mmu->regs[offset / 4u];
}

static void write32(void *context, uint32_t offset, uint32_t value)
{
    struct fake_sysmmu *mmu = context;
    mmu->regs[offset / 4u] = value;
    ++mmu->writes;
}

static void stage_base_and_cfg(void)
{
    struct fake_sysmmu mmu = {0};
    struct exynos_sysmmu_v7_io io = {&mmu, read32, write32};
    struct exynos_sysmmu_v7_tables tables = {0};
    mmu.regs[EXYNOS_SYSMMU_V7_CFG / 4u] = 0xA5A5A5A5u;

    assert(exynos_sysmmu_v7_tables_init(&tables, clean));
    assert(exynos_sysmmu_v7_stage_page_table(&io, &tables));
    assert(mmu.regs[EXYNOS_SYSMMU_V7_CTRL / 4u] ==
           EXYNOS_SYSMMU_V7_CTRL_DISABLE);
    assert(mmu.regs[EXYNOS_SYSMMU_V7_PT_BASE_PPN / 4u] ==
           (uint32_t)(tables.l1_physical >> 12));
    assert((mmu.regs[EXYNOS_SYSMMU_V7_CFG / 4u] &
            (EXYNOS_SYSMMU_V7_CFG_DMA_COHERENT |
             EXYNOS_SYSMMU_V7_CFG_FIRST_LEVEL_CACHE)) ==
           (EXYNOS_SYSMMU_V7_CFG_DMA_COHERENT |
            EXYNOS_SYSMMU_V7_CFG_FIRST_LEVEL_CACHE));
    assert(mmu.regs[EXYNOS_SYSMMU_V7_TLB_FLUSH / 4u] == 1u);
    exynos_sysmmu_v7_tables_destroy(&tables);
}

static void live_mapping_flushes_tlb(void)
{
    struct fake_sysmmu mmu = {0};
    struct exynos_sysmmu_v7_io io = {&mmu, read32, write32};
    struct exynos_sysmmu_v7_tables tables = {0};

    assert(exynos_sysmmu_v7_tables_init(&tables, clean));
    assert(exynos_sysmmu_v7_stage_page_table(&io, &tables));
    mmu.regs[EXYNOS_SYSMMU_V7_TLB_FLUSH / 4u] = 0u;
    assert(exynos_sysmmu_v7_map_page_live(&io, &tables,
        0x10000000u, 0x20000000u, true));
    assert(mmu.regs[EXYNOS_SYSMMU_V7_TLB_FLUSH / 4u] == 1u);
    mmu.regs[EXYNOS_SYSMMU_V7_TLB_FLUSH / 4u] = 0u;
    assert(exynos_sysmmu_v7_unmap_page_live(&io, &tables, 0x10000000u));
    assert(mmu.regs[EXYNOS_SYSMMU_V7_TLB_FLUSH / 4u] == 1u);
    exynos_sysmmu_v7_tables_destroy(&tables);
}


static void board_session_stays_blocked_until_explicit_owner(void)
{
    struct fake_sysmmu mmu = {0};
    struct exynos_sysmmu_v7_io io = {&mmu, read32, write32};
    struct exynos_sysmmu_v7_session session = {0};

    assert(!exynos_sysmmu_v7_session_prepare(&session, &io, false, clean));
    assert(exynos_sysmmu_v7_session_prepare(&session, &io, true, clean));
    assert(exynos_sysmmu_v7_session_ready(&session));
    assert(mmu.regs[EXYNOS_SYSMMU_V7_CTRL / 4u] ==
           EXYNOS_SYSMMU_V7_CTRL_DISABLE);
    assert(exynos_sysmmu_v7_session_map_page(&session,
        0x10000000u, 0x21000000u, true));
    assert(exynos_sysmmu_v7_session_unmap_page(&session, 0x10000000u));
    assert(!exynos_sysmmu_v7_session_destroy(&session, false));
    assert(exynos_sysmmu_v7_session_destroy(&session, true));
    assert(!exynos_sysmmu_v7_session_ready(&session));
}

int main(void)
{
    stage_base_and_cfg();
    live_mapping_flushes_tlb();
    board_session_stays_blocked_until_explicit_owner();
    puts("Exynos SYSMMU v7 attach: 3 scenarios passed");
    return 0;
}
