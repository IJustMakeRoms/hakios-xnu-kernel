/*
 * Exynos 7885/7904 IDMA-G0 linear framebuffer programming for SM-T510.
 *
 * Register fields and programming order adapted from Samsung's
 * drivers/video/fbdev/exynos/dpu_7885/dpp_reg.c and regs-dpp.h,
 * gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * This programs a validated, already-mapped 32-bit IOVA. It does not create
 * an SMMU mapping, enable the DMA engine, force an SFR update, or start
 * DECON scanout. The caller must keep the mapping and backing memory alive.
 */
#ifndef HAKIOS_EXYNOS_IDMA_G0_FRAMEBUFFER_H
#define HAKIOS_EXYNOS_IDMA_G0_FRAMEBUFFER_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_hw.h"

#define EXYNOS_IDMA_ENABLE                 0x0000u
#define EXYNOS_IDMA_IN_CON                 0x0008u
#define EXYNOS_IDMA_OUT_CON                0x000cu
#define EXYNOS_IDMA_SRC_SIZE               0x0010u
#define EXYNOS_IDMA_SRC_OFFSET             0x0014u
#define EXYNOS_IDMA_IMG_SIZE               0x0018u
#define EXYNOS_IDMA_BASE_ADDR_Y            0x0040u
#define EXYNOS_IDMA_BASE_ADDR_C            0x0044u

#define EXYNOS_IDMA_IMG_FORMAT_SHIFT       11u
#define EXYNOS_IDMA_IMG_FORMAT_MASK        (0x1fu << EXYNOS_IDMA_IMG_FORMAT_SHIFT)
#define EXYNOS_IDMA_IN_FLIP_MASK           (0x3u << 8)
#define EXYNOS_IDMA_AFBC_ENABLE            (1u << 7)
#define EXYNOS_IDMA_AFBC_TIMEOUT_ENABLE    (1u << 6)
#define EXYNOS_IDMA_CHROMA_STRIDE_SELECT   (1u << 4)
#define EXYNOS_IDMA_BLOCK_ENABLE           (1u << 3)
#define EXYNOS_IDMA_IMG_FORMAT_ARGB8888    0u
#define EXYNOS_IDMA_IMG_FORMAT_ABGR8888    1u
#define EXYNOS_IDMA_IMG_FORMAT_RGBA8888    2u
#define EXYNOS_IDMA_IMG_FORMAT_BGRA8888    3u
#define EXYNOS_IDMA_IMG_FORMAT_XRGB8888    4u
#define EXYNOS_IDMA_IMG_FORMAT_XBGR8888    5u
#define EXYNOS_IDMA_IMG_FORMAT_RGBX8888    6u
#define EXYNOS_IDMA_IMG_FORMAT_BGRX8888    7u
#define EXYNOS_IDMA_OUT_ALPHA_SHIFT        24u
#define EXYNOS_IDMA_OUT_ALPHA_MASK         (0xffu << EXYNOS_IDMA_OUT_ALPHA_SHIFT)

#define EXYNOS_IDMA_FB_OK                  0
#define EXYNOS_IDMA_FB_BAD_ARGUMENT       -1
#define EXYNOS_IDMA_FB_UNMAPPED           -2
#define EXYNOS_IDMA_FB_UNSUPPORTED_LAYOUT -3

struct exynos_idma_g0_io {
    void *context;
    uint32_t (*read32)(void *context, uint32_t offset);
    void (*write32)(void *context, uint32_t offset, uint32_t value);
};

/*
 * Mapping evidence must come from the platform's SMMU/DMA mapper, not from
 * a physical-address cast. cpu_cache_clean means the framebuffer has been
 * cleaned/synchronised for device reads before this configuration call.
 */
struct exynos_idma_g0_mapping {
    uint64_t iova;
    uint64_t mapped_bytes;
    bool iommu_mapping_active;
    bool cpu_cache_clean;
};

struct exynos_idma_g0_framebuffer {
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
    uint32_t format;
};

static inline bool
exynos_idma_g0_io_valid(const struct exynos_idma_g0_io *io)
{
    return io != 0 && io->read32 != 0 && io->write32 != 0;
}

static inline int
exynos_t510_idma_g0_configure_framebuffer(
    const struct exynos_idma_g0_io *io,
    const struct exynos_idma_g0_mapping *mapping,
    const struct exynos_idma_g0_framebuffer *fb)
{
    uint64_t required_bytes;
    uint32_t in_con;
    uint32_t in_size;
    uint32_t img_size;

    if (!exynos_idma_g0_io_valid(io) || mapping == 0 || fb == 0)
        return EXYNOS_IDMA_FB_BAD_ARGUMENT;

    if (!mapping->iommu_mapping_active || !mapping->cpu_cache_clean ||
        mapping->iova == 0u || mapping->iova > UINT32_MAX ||
        (mapping->iova & 0x3u) != 0u)
        return EXYNOS_IDMA_FB_UNMAPPED;

    if (fb->width != EXYNOS7904_PANEL_WIDTH ||
        fb->height != EXYNOS7904_PANEL_HEIGHT ||
        fb->width > 0xffffu || fb->height > 0x1fffu ||
        fb->format > EXYNOS_IDMA_IMG_FORMAT_BGRX8888)
        return EXYNOS_IDMA_FB_UNSUPPORTED_LAYOUT;

    /*
     * This IDMA-G0 RGB path has no independent luma-stride register.
     * Require tightly packed 32-bit pixels rather than silently misreading
     * a padded GOP framebuffer.
     */
    if (fb->width > UINT32_MAX / 4u ||
        fb->stride_bytes != fb->width * 4u)
        return EXYNOS_IDMA_FB_UNSUPPORTED_LAYOUT;

    required_bytes = (uint64_t)fb->stride_bytes * fb->height;
    if (required_bytes / fb->height != fb->stride_bytes ||
        mapping->mapped_bytes < required_bytes ||
        mapping->iova > UINT32_MAX - (required_bytes - 1u))
        return EXYNOS_IDMA_FB_UNMAPPED;

    in_size = (fb->height << 16) | fb->width;
    img_size = (fb->height << 16) | fb->width;

    /* Match Samsung dma_reg_set_img_format() without clobbering other bits. */
    in_con = io->read32(io->context, EXYNOS_IDMA_IN_CON);
    /* Force the simple linear RGB path; do not inherit AFBC/block/flip state. */
    in_con &= ~(EXYNOS_IDMA_IMG_FORMAT_MASK |
                EXYNOS_IDMA_IN_FLIP_MASK |
                EXYNOS_IDMA_AFBC_ENABLE |
                EXYNOS_IDMA_AFBC_TIMEOUT_ENABLE |
                EXYNOS_IDMA_CHROMA_STRIDE_SELECT |
                EXYNOS_IDMA_BLOCK_ENABLE);
    in_con |= (fb->format << EXYNOS_IDMA_IMG_FORMAT_SHIFT) &
              EXYNOS_IDMA_IMG_FORMAT_MASK;
    io->write32(io->context, EXYNOS_IDMA_IN_CON, in_con);

    /* Full-frame source and image geometry; no crop or block mode. */
    io->write32(io->context, EXYNOS_IDMA_SRC_SIZE, in_size);
    io->write32(io->context, EXYNOS_IDMA_SRC_OFFSET, 0u);
    io->write32(io->context, EXYNOS_IDMA_IMG_SIZE, img_size);

    /* Linear RGB uses the Y/base plane only. */
    io->write32(io->context, EXYNOS_IDMA_BASE_ADDR_C, 0u);
    io->write32(io->context, EXYNOS_IDMA_BASE_ADDR_Y,
                (uint32_t)mapping->iova);

    /* Opaque output alpha, preserving unrelated control bits. */
    in_con = io->read32(io->context, EXYNOS_IDMA_OUT_CON);
    in_con &= ~EXYNOS_IDMA_OUT_ALPHA_MASK;
    in_con |= EXYNOS_IDMA_OUT_ALPHA_MASK;
    io->write32(io->context, EXYNOS_IDMA_OUT_CON, in_con);

    return EXYNOS_IDMA_FB_OK;
}

#endif /* HAKIOS_EXYNOS_IDMA_G0_FRAMEBUFFER_H */
