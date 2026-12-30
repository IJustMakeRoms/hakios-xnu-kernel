/*
 * Exynos 7885/7904 DECON-F video-path geometry for SM-T510.
 *
 * Adapted from Samsung decon_reg_set_data_path(),
 * decon_reg_config_data_path_size(), and
 * decon_reg_set_blender_bg_image_size() in:
 * gta3xlwifi-dev/android_kernel_gta3xlwifi,
 * commit 18ac31143afefd3225e46410179091c01ce29d0f (GPL-2.0).
 *
 * This selects the single-DSIM0, uncompressed path and sizes its pipeline.
 * It deliberately does NOT enable a window, program an IDMA address,
 * request a shadow update, or start scanout. Those require a valid IOVA
 * from the DPP/SMMU mapping path first.
 */
#ifndef HAKIOS_EXYNOS_DECON_VIDEO_PATH_H
#define HAKIOS_EXYNOS_DECON_VIDEO_PATH_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_dsim_t510_profile.h"

#define EXYNOS_DECON_DATA_PATH_CONTROL_2 0x0230u
#define EXYNOS_DECON_SPLITTER_SIZE_0     0x0100u
#define EXYNOS_DECON_SPLITTER_SIZE_1     0x0104u
#define EXYNOS_DECON_SPLITTER_SPLIT_IDX  0x0108u
#define EXYNOS_DECON_SPLITTER_OVERLAP    0x010cu
#define EXYNOS_DECON_FRAME_FIFO0_SIZE_0  0x0120u
#define EXYNOS_DECON_FRAME_FIFO0_SIZE_1  0x0124u
#define EXYNOS_DECON_FRAME_FIFO_TH       0x0130u
#define EXYNOS_DECON_FORMATTER0_SIZE_0   0x01a0u
#define EXYNOS_DECON_FORMATTER0_SIZE_1   0x01a4u
#define EXYNOS_DECON_BLENDER_BG_SIZE_0   0x0200u
#define EXYNOS_DECON_BLENDER_BG_SIZE_1   0x0204u

#define EXYNOS_DECON_PATH_NOCOMP_FF0_FMT0_DSIM0 0x001u
#define EXYNOS_DECON_ENHANCE_PATH_MASK          (0x7u << 12)
#define EXYNOS_DECON_DATA_PATH_MASK             0x1ffu

enum exynos_decon_video_path_result {
    EXYNOS_DECON_VIDEO_PATH_CONFIGURED = 0,
    EXYNOS_DECON_VIDEO_PATH_BAD_ARGUMENT = -1
};

struct exynos_decon_io {
    void *context;
    uint32_t (*read32)(void *context, uint32_t offset);
    void (*write32)(void *context, uint32_t offset, uint32_t value);
};

static inline bool
exynos_decon_io_valid(const struct exynos_decon_io *io)
{
    return io != 0 && io->read32 != 0 && io->write32 != 0;
}

static inline enum exynos_decon_video_path_result
exynos_t510_decon_configure_video_path(const struct exynos_decon_io *io)
{
    const uint32_t width = EXYNOS_T510_PANEL_WIDTH;
    const uint32_t height = EXYNOS_T510_PANEL_HEIGHT;
    const uint32_t count = width * height;
    uint32_t path;

    if (!exynos_decon_io_valid(io) ||
        width == 0u || height == 0u ||
        width > 0x3fffu || height > 0x3fffu ||
        count / width != height)
        return EXYNOS_DECON_VIDEO_PATH_BAD_ARGUMENT;

    /*
     * Samsung's DECON-F path selector: no compression -> frame FIFO 0
     * -> formatter 0 -> DSIM interface 0; enhancement path disabled.
     */
    path = io->read32(io->context, EXYNOS_DECON_DATA_PATH_CONTROL_2);
    path &= ~(EXYNOS_DECON_DATA_PATH_MASK |
              EXYNOS_DECON_ENHANCE_PATH_MASK);
    path |= EXYNOS_DECON_PATH_NOCOMP_FF0_FMT0_DSIM0;
    io->write32(io->context, EXYNOS_DECON_DATA_PATH_CONTROL_2, path);

    /* Match vendor config_data_path_size() for single DSIM0. */
    io->write32(io->context, EXYNOS_DECON_SPLITTER_SIZE_0,
                (height << 16) | (width * 2u));
    io->write32(io->context, EXYNOS_DECON_SPLITTER_SIZE_1, count);
    io->write32(io->context, EXYNOS_DECON_SPLITTER_SPLIT_IDX, width);
    io->write32(io->context, EXYNOS_DECON_SPLITTER_OVERLAP, 0u);

    io->write32(io->context, EXYNOS_DECON_FRAME_FIFO0_SIZE_0,
                (height << 16) | width);
    io->write32(io->context, EXYNOS_DECON_FRAME_FIFO0_SIZE_1, count);
    path = io->read32(io->context, EXYNOS_DECON_FRAME_FIFO_TH);
    io->write32(io->context, EXYNOS_DECON_FRAME_FIFO_TH,
                (path & 0xffff0000u) | width);

    io->write32(io->context, EXYNOS_DECON_FORMATTER0_SIZE_0,
                (height << 16) | width);
    io->write32(io->context, EXYNOS_DECON_FORMATTER0_SIZE_1, count);
    io->write32(io->context, EXYNOS_DECON_BLENDER_BG_SIZE_0,
                (height << 16) | width);
    io->write32(io->context, EXYNOS_DECON_BLENDER_BG_SIZE_1, count);

    return EXYNOS_DECON_VIDEO_PATH_CONFIGURED;
}

#endif /* HAKIOS_EXYNOS_DECON_VIDEO_PATH_H */
