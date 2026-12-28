/*
 * Samsung Exynos 7885/7904 DPP0 + IDMA-G0 register definitions.
 *
 * Offsets are taken from the SM-T510 vendor kernel:
 * drivers/video/fbdev/exynos/dpu_7885/regs-dpp.h
 *
 * Register map only. No reset, clock, power, IOMMU or DMA programming here.
 */
#ifndef HAKIOS_EXYNOS_DPP_H
#define HAKIOS_EXYNOS_DPP_H

/* SM-T510 DTS resources for idma_g0 / DPP0. */
#define EXYNOS7904_DPP0_BASE             0x14851000u
#define EXYNOS7904_DPP0_SIZE             0x00001000u
#define EXYNOS7904_IDMA_G0_BASE          0x148B1000u
#define EXYNOS7904_IDMA_G0_SIZE          0x00001000u
#define EXYNOS7904_DPU_DMA_BASE          0x148B0000u
#define EXYNOS7904_DPU_DMA_SIZE          0x00000100u

/* IDMA-G0 registers, relative to EXYNOS7904_IDMA_G0_BASE. */
#define EXYNOS_IDMA_ENABLE               0x0000u
#define EXYNOS_IDMA_IRQ                  0x0004u
#define EXYNOS_IDMA_IN_CON               0x0008u
#define EXYNOS_IDMA_OUT_CON              0x000cu
#define EXYNOS_IDMA_SRC_SIZE             0x0010u
#define EXYNOS_IDMA_SRC_OFFSET           0x0014u
#define EXYNOS_IDMA_IMG_SIZE             0x0018u
#define EXYNOS_IDMA_CHROMINANCE_STRIDE   0x0020u
#define EXYNOS_IDMA_IN_BASE_ADDR_Y       0x0040u
#define EXYNOS_IDMA_IN_BASE_ADDR_C       0x0044u
#define EXYNOS_IDMA_CFG_ERR_STATE        0x0870u

#define EXYNOS_IDMA_ENABLE_SRESET        (1u << 24)
#define EXYNOS_IDMA_ENABLE_CLOCK_GATES   ((1u << 10) | (1u << 9))
#define EXYNOS_IDMA_ENABLE_FRAME_START_FORCE (1u << 5)
#define EXYNOS_IDMA_ENABLE_SFR_UPDATE_FORCE (1u << 4)
#define EXYNOS_IDMA_ENABLE_OP_STATUS     (1u << 2)
#define EXYNOS_IDMA_ENABLE_SECURE_MODE   (1u << 0)

#define EXYNOS_IDMA_IRQ_FRAMEDONE        (1u << 16)
#define EXYNOS_IDMA_IRQ_CONFIG_ERROR     (1u << 21)
#define EXYNOS_IDMA_IRQ_READ_SLAVE_ERROR (1u << 19)
#define EXYNOS_IDMA_IRQ_DEADLOCK         (1u << 17)

#define EXYNOS_IDMA_FORMAT_SHIFT         11u
#define EXYNOS_IDMA_FORMAT_MASK          (0x1fu << EXYNOS_IDMA_FORMAT_SHIFT)
#define EXYNOS_IDMA_FORMAT_ARGB8888      (0u << EXYNOS_IDMA_FORMAT_SHIFT)
#define EXYNOS_IDMA_FORMAT_XRGB8888      (4u << EXYNOS_IDMA_FORMAT_SHIFT)
#define EXYNOS_IDMA_FORMAT_RGB565        (8u << EXYNOS_IDMA_FORMAT_SHIFT)
#define EXYNOS_IDMA_SRC_HEIGHT(v)        (((v) & 0x3fffu) << 16)
#define EXYNOS_IDMA_SRC_WIDTH(v)         ((v) & 0xffffu)
#define EXYNOS_IDMA_IMG_HEIGHT(v)        (((v) & 0x1fffu) << 16)
#define EXYNOS_IDMA_IMG_WIDTH(v)         ((v) & 0x1fffu)

#endif /* HAKIOS_EXYNOS_DPP_H */
