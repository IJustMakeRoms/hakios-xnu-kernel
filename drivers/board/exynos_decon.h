/*
 * Samsung Exynos 7885/7904 DECON-F register definitions.
 *
 * Register offsets are taken from the SM-T510 vendor kernel's
 * drivers/video/fbdev/exynos/dpu_7885/regs-decon.h.
 *
 * This file deliberately defines the register map only. It does not imply
 * that clocks, power domains, DSI, or the panel have been initialized.
 */
#ifndef HAKIOS_EXYNOS_DECON_H
#define HAKIOS_EXYNOS_DECON_H

/* SM-T510 Exynos 7904 DECON-F physical register window. */
#define EXYNOS7904_DECON_F_BASE                 0x14860000u
#define EXYNOS7904_DECON_F_SIZE                 0x00010000u

/* Global control and status. */
#define DECON_GLOBAL_CONTROL                    0x0000u
#define DECON_GLOBAL_CONTROL_SRESET             (1u << 28)
#define DECON_GLOBAL_CONTROL_RUN_STATUS         (1u << 4)
#define DECON_GLOBAL_CONTROL_IDLE_STATUS        (1u << 5)
#define DECON_GLOBAL_CONTROL_ENABLE             (1u << 1)
#define DECON_GLOBAL_CONTROL_ENABLE_F           (1u << 0)

/* Interrupt control/status. */
#define DECON_INTERRUPT_ENABLE                  0x0040u
#define DECON_INTERRUPT_PENDING                 0x004cu
#define DECON_INT_FRAME_DONE                    (1u << 13)
#define DECON_INT_FRAME_START                   (1u << 12)
#define DECON_INT_UNDERFLOW                     (1u << 8)
#define DECON_INT_EXTRA                         (1u << 4)

/* Shadow-register update request. */
#define DECON_SHADOW_REG_UPDATE_REQ             0x0060u
#define DECON_SHADOW_UPDATE_GLOBAL              (1u << 31)
#define DECON_SHADOW_UPDATE_WIN(n)              (1u << (n))

/* Software/hardware frame trigger. */
#define DECON_HW_SW_TRIG_CONTROL                0x0070u
#define DECON_HW_TRIG_SELECT_MASK               (0x3u << 24)
#define DECON_HW_TRIG_SELECT_DDI0               (0x0u << 24)
#define DECON_SW_TRIG_ENABLE                    (1u << 8)
#define DECON_HW_TRIG_MASK_DECON                (1u << 4)
#define DECON_SW_TRIG_TIMER_CLEAR               (1u << 3)
#define DECON_SW_TRIG_TIMER_ENABLE              (1u << 2)
#define DECON_HW_TRIG_ENABLE                    (1u << 0)

/* Display interface timing and dimensions. */
#define DECON_DISPIF_CONTROL                    0x0140u
#define DECON_DISPIF_TIMING_CONTROL_0           0x0150u
#define DECON_DISPIF_TIMING_CONTROL_1           0x0154u
#define DECON_DISPIF_TIMING_CONTROL_2           0x0158u
#define DECON_DISPIF_TIMING_CONTROL_3           0x015cu
#define DECON_DISPIF_SIZE_CONTROL_0             0x0160u
#define DECON_DISPIF_SIZE_CONTROL_1             0x0164u

/* Window register bank. */
#define DECON_WIN_CONTROL_0(n)                  (0x1000u + ((n) * 0x30u))
#define DECON_WIN_CONTROL_1(n)                  (0x1004u + ((n) * 0x30u))
#define DECON_WIN_START_POSITION(n)             (0x1008u + ((n) * 0x30u))
#define DECON_WIN_END_POSITION(n)               (0x100cu + ((n) * 0x30u))
#define DECON_WIN_COLORMAP_0(n)                 (0x1010u + ((n) * 0x30u))
#define DECON_WIN_COLORMAP_1(n)                 (0x1014u + ((n) * 0x30u))
#define DECON_WIN_START_TIME_CONTROL(n)         (0x1018u + ((n) * 0x30u))
#define DECON_WIN_PIXEL_COUNT(n)                (0x101cu + ((n) * 0x30u))


/* Window control fields from the same vendor register map. */
#define DECON_WIN_ALPHA1(v)                    (((v) & 0xffu) << 24)
#define DECON_WIN_ALPHA0(v)                    (((v) & 0xffu) << 16)
#define DECON_WIN_FUNC(v)                      (((v) & 0x0fu) << 8)
#define DECON_WIN_SOFT_RESET                   (1u << 4)
#define DECON_WIN_ALPHA_MULT_SRC_SEL(v)        (((v) & 0x3u) << 0)
#define DECON_WIN_START_Y(v)                   (((v) & 0x3fffu) << 16)
#define DECON_WIN_START_X(v)                   (((v) & 0x3fffu) << 0)
#define DECON_WIN_END_Y(v)                     (((v) & 0x3fffu) << 16)
#define DECON_WIN_END_X(v)                     (((v) & 0x3fffu) << 0)
#define DECON_WIN_MAPCOLOR_A(v)                (((v) & 0xffu) << 16)
#define DECON_WIN_MAPCOLOR_R(v)                (((v) & 0xffu) << 0)
#define DECON_WIN_MAPCOLOR_G(v)                (((v) & 0xffu) << 16)
#define DECON_WIN_MAPCOLOR_B(v)                (((v) & 0xffu) << 0)
#define DECON_WIN_ENABLE(n)                    (1u << (4u * (n)))
#define DECON_WIN_MAPCOLOR_ENABLE(n)           (1u << (4u * (n) + 1u))
#define DECON_WIN_PIXEL_COUNT(n)               (0x101cu + ((n) * 0x30u))


/* Additional DECON-F controls verified against Samsung's T510 vendor header. */
#define DECON_GLOBAL_OPERATION_MODE_F          (1u << 8)
#define DECON_GLOBAL_OPERATION_MODE_RGBIF_F    (0u << 8)
#define DECON_GLOBAL_OPERATION_MODE_I80IF_F    (1u << 8)
#define DECON_SRAM_SHARE_ENABLE                0x0030u
#define DECON_EXTRA_INTERRUPT_ENABLE           0x0044u
#define DECON_EXTRA_INTERRUPT_PENDING          0x0050u
#define DECON_CLOCK_CONTROL_0                  0x00f0u
#define DECON_DATA_PATH_CONTROL_0              0x0214u
#define DECON_DATA_PATH_CONTROL_1              0x0218u
#define DECON_DATA_PATH_CONTROL_2              0x0230u
#define DECON_WIN_ENABLE_BIT(n)                (1u << (4u * (n)))
#define DECON_WIN_MAPCOLOR_ENABLE_BIT(n)       (1u << (4u * (n) + 1u))
#define DECON_WIN_CHANNEL_MAP(n, channel)      (((channel) & 0x3u) << (4u * (n)))
#define DECON_WIN_CHANNEL_MAP_MASK(n)          (0x3u << (4u * (n)))
#define DECON_FRAME_FIFO_0_SIZE_CONTROL_0      0x0120u
#define DECON_FRAME_FIFO_0_SIZE_CONTROL_1      0x0124u
#define DECON_FRAME_FIFO_1_SIZE_CONTROL_0      0x0128u
#define DECON_FRAME_FIFO_1_SIZE_CONTROL_1      0x012cu
#define DECON_FORMATTER_CONTROL                0x0190u
#define DECON_FORMATTER_0_SIZE_CONTROL_0       0x01a0u
#define DECON_FORMATTER_0_SIZE_CONTROL_1       0x01a4u
#define DECON_BLENDER_BG_IMAGE_SIZE_0          0x0200u
#define DECON_BLENDER_BG_IMAGE_SIZE_1          0x0204u

/*
 * DECON is not safe to reinitialize from this register map alone.
 * The SM-T510 uses a DECON clock gate and pd_dispaud power domain, plus
 * DPP0, DSIM0, PHY and HX8279D panel sequencing. Preserve bootloader scanout
 * until those dependencies and framebuffer ownership are handled.
 */

#endif /* HAKIOS_EXYNOS_DECON_H */
