/*
 * Exynos 7885/7904 SYSMMU v7 controller control.
 *
 * Register offsets and control sequence are ported from Samsung's
 * exynos-iommu.h, gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * deprecated/android-4.4-p (GPL-2.0).
 *
 * This is the controller's bounded block/enable/disable primitive only.
 * It does not allocate page tables, program PT_BASE_PPN, configure secure
 * ports, or attach the DPU. The caller must establish register ownership.
 */
#ifndef HAKIOS_EXYNOS_SYSMMU_V7_H
#define HAKIOS_EXYNOS_SYSMMU_V7_H

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS_SYSMMU_V7_CTRL             0x000u
#define EXYNOS_SYSMMU_V7_CFG              0x004u
#define EXYNOS_SYSMMU_V7_STATUS           0x008u
#define EXYNOS_SYSMMU_V7_PT_BASE_PPN      0x00Cu
#define EXYNOS_SYSMMU_V7_TLB_FLUSH        0x010u
#define EXYNOS_SYSMMU_V7_TLB_FLUSH_ENTRY  0x014u
#define EXYNOS_SYSMMU_V7_TLB_FLUSH_RANGE  0x018u
#define EXYNOS_SYSMMU_V7_RANGE_START      0x020u
#define EXYNOS_SYSMMU_V7_RANGE_END        0x024u
#define EXYNOS_SYSMMU_V7_VERSION          0x034u
#define EXYNOS_SYSMMU_V7_CAPA1            0x038u
#define EXYNOS_SYSMMU_V7_INT_STATUS       0x060u
#define EXYNOS_SYSMMU_V7_INT_CLEAR        0x064u
#define EXYNOS_SYSMMU_V7_FAULT_AR         0x070u
#define EXYNOS_SYSMMU_V7_FAULT_AR_INFO    0x078u
#define EXYNOS_SYSMMU_V7_FAULT_AW         0x080u
#define EXYNOS_SYSMMU_V7_FAULT_AW_INFO    0x088u
#define EXYNOS_SYSMMU_V7_PUBLIC_WAY_CFG   0x120u
#define EXYNOS_SYSMMU_V7_CAPA0            0x870u
#define EXYNOS_SYSMMU_V7_CAPA1_V7         0x874u

#define EXYNOS_SYSMMU_V7_CTRL_ENABLE        0x5u
#define EXYNOS_SYSMMU_V7_CTRL_BLOCK         0x7u
#define EXYNOS_SYSMMU_V7_CTRL_DISABLE       0x0u
#define EXYNOS_SYSMMU_V7_CTRL_BLOCK_DISABLE 0x3u
#define EXYNOS_SYSMMU_V7_BLOCK_POLL_LIMIT   4096u

#define EXYNOS_SYSMMU_V7_CFG_MASK       0x301F1F8Cu
#define EXYNOS_SYSMMU_V7_CFG_ACGEN      (1u << 24)
#define EXYNOS_SYSMMU_V7_CFG_FLPDCACHE  (1u << 20)
#define EXYNOS_SYSMMU_V7_CFG_QOS_OVERRIDE (1u << 11)
#define EXYNOS_SYSMMU_V7_CFG_QOS(n)     (((uint32_t)(n) & 0xFu) << 7)

struct exynos_sysmmu_v7_io {
    void *context;
    uint32_t (*read32)(void *context, uint32_t offset);
    void (*write32)(void *context, uint32_t offset, uint32_t value);
};

static inline bool
exynos_sysmmu_v7_io_valid(const struct exynos_sysmmu_v7_io *io)
{
    return io && io->read32 && io->write32;
}

/*
 * Match Samsung's control sequence: request BLOCK, wait for STATUS bit 0,
 * then select ENABLE or DISABLE. Unlike the vendor kernel's BUG_ON timeout,
 * a timeout is returned to the caller so a display bring-up cannot panic
 * the whole system.
 */
static inline bool
exynos_sysmmu_v7_control(
    const struct exynos_sysmmu_v7_io *io, bool enable)
{
    uint32_t count;
    uint32_t control;

    if (!exynos_sysmmu_v7_io_valid(io))
        return false;

    io->write32(io->context, EXYNOS_SYSMMU_V7_CTRL,
                EXYNOS_SYSMMU_V7_CTRL_BLOCK);

    for (count = 0; count < EXYNOS_SYSMMU_V7_BLOCK_POLL_LIMIT; ++count) {
        if (io->read32(io->context, EXYNOS_SYSMMU_V7_STATUS) & 1u)
            break;
    }
    if (count == EXYNOS_SYSMMU_V7_BLOCK_POLL_LIMIT)
        return false;

    control = enable ? EXYNOS_SYSMMU_V7_CTRL_ENABLE :
                       EXYNOS_SYSMMU_V7_CTRL_DISABLE;
    io->write32(io->context, EXYNOS_SYSMMU_V7_CTRL, control);
    return true;
}

/* Invalidate the complete SYSMMU translation lookaside buffer. */
static inline bool
exynos_sysmmu_v7_tlb_invalidate_all(const struct exynos_sysmmu_v7_io *io)
{
    if (!exynos_sysmmu_v7_io_valid(io))
        return false;

    io->write32(io->context, EXYNOS_SYSMMU_V7_TLB_FLUSH, 1u);
    return true;
}

#endif /* HAKIOS_EXYNOS_SYSMMU_V7_H */
