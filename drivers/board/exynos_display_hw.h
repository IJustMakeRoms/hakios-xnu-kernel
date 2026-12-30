/*
 * SM-T510 (Exynos 7904) display hardware resources.
 *
 * Addresses and reserved-memory range are from the gta3xlwifi vendor DTS:
 * exynos7885.dts and exynos7885-rmem.dtsi.
 *
 * Resource description only. This header does not enable clocks, power
 * domains, DSI lanes, DMA, or display scanout.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_HW_H
#define HAKIOS_EXYNOS_DISPLAY_HW_H

/* Display pipeline register windows. */
#define EXYNOS7904_DECON_F_BASE             0x14860000u
#define EXYNOS7904_DECON_F_SIZE             0x00010000u
#define EXYNOS7904_DSIM0_BASE               0x14870000u
#define EXYNOS7904_DSIM0_SIZE               0x00000100u
#define EXYNOS7904_DPP0_BASE                0x14851000u
#define EXYNOS7904_DPP0_SIZE                0x00001000u
#define EXYNOS7904_IDMA_G0_BASE             0x148B1000u
#define EXYNOS7904_IDMA_G0_SIZE             0x00001000u
#define EXYNOS7904_DPU_DMA_BASE             0x148B0000u
#define EXYNOS7904_DPU_DMA_SIZE             0x00000100u

/* DPU System MMU v7 register window, from the vendor exynos7885 DTS. */
#define EXYNOS7904_SYSMMU_DPU_BASE          0x148C0000u
#define EXYNOS7904_SYSMMU_DPU_SIZE          0x00009000u

/* MIPI D-PHY system register window, separate from DSIM controller regs. */
#define EXYNOS7904_MIPI_DPHY_BASE           0x11C80000u

/* Firmware/vendor-kernel framebuffer handover reservation. */
#define EXYNOS7904_FB_HANDOVER_BASE         0xEC000000u
#define EXYNOS7904_FB_HANDOVER_SIZE         0x01400000u

/* The panel is 1200x1920; framebuffer format/stride are not inferred here. */
#define EXYNOS7904_PANEL_WIDTH              1200u
#define EXYNOS7904_PANEL_HEIGHT             1920u

/*
 * The display blocks share the pd_dispaud power domain. The DPP path also
 * depends on the DPU SMMU/IOMMU. Do not touch these windows until HakiOS has
 * established ownership, mapped the MMIO range, and safely managed power.
 */

#endif /* HAKIOS_EXYNOS_DISPLAY_HW_H */
