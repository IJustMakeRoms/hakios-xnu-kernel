/*
 * Samsung S3C-compatible I2C controller register map used by Exynos 7904 I2C4.
 *
 * Source: Samsung gta3xlwifi kernel, i2c-s3c2410.c and Exynos 7904 device tree.
 * I2C4 physical base: 0x13870000; register window: 0x100; IRQ: GIC SPI 252.
 *
 * This file defines the documented register interface only. It deliberately
 * does not enable the clock, configure pinmux, or start transfers: the parent
 * clock rate and QCH handshake must be established before MMIO is enabled.
 */
#ifndef _HAKIOS_EXYNOS7904_S3C_I2C_H_
#define _HAKIOS_EXYNOS7904_S3C_I2C_H_

#include <stdbool.h>
#include <stdint.h>

#define EXYNOS7904_I2C4_PHYS_BASE       UINT64_C(0x13870000)
#define EXYNOS7904_I2C4_REG_SIZE        0x100u
#define EXYNOS7904_I2C4_GIC_SPI         252u

#define S3C_IICCON                      0x00u
#define S3C_IICSTAT                     0x04u
#define S3C_IICADD                      0x08u
#define S3C_IICDS                       0x0cu
#define S3C_IICLC                       0x10u

#define S3C_IICCON_SCALE_MASK           0x0fu
#define S3C_IICCON_IRQ_PENDING          (1u << 4)
#define S3C_IICCON_IRQ_ENABLE           (1u << 5)
#define S3C_IICCON_TX_DIV_512            (1u << 6)
#define S3C_IICCON_ACK_ENABLE           (1u << 7)

#define S3C_IICSTAT_MODE_MASK            (3u << 6)
#define S3C_IICSTAT_SLAVE_RX             (0u << 6)
#define S3C_IICSTAT_SLAVE_TX             (1u << 6)
#define S3C_IICSTAT_MASTER_RX            (2u << 6)
#define S3C_IICSTAT_MASTER_TX            (3u << 6)
#define S3C_IICSTAT_START_BUSY           (1u << 5)
#define S3C_IICSTAT_TXRX_ENABLE          (1u << 4)
#define S3C_IICSTAT_ARBITRATION_LOST     (1u << 3)
#define S3C_IICSTAT_LAST_BIT             (1u << 0)

#define S3C_IICLC_SDA_DELAY_MASK         (3u << 0)
#define S3C_IICLC_FILTER_ENABLE          (1u << 2)

#define S3C_I2C_DEFAULT_RATE_HZ          100000u
#define S3C_I2C_PANEL_RATE_HZ            400000u
#define S3C_I2C_MAX_POLL_US              1000000u
#define S3C_I2C_BUS_ACQUIRE_TIMEOUT_MS   400u
#define S3C_I2C_IDLE_TIMEOUT_US          5000u

/* Build IICSTAT's initial master-mode value before asserting START. */
static inline uint32_t
exynos7904_s3c_i2c_master_stat(bool read)
{
	return (read ? S3C_IICSTAT_MASTER_RX : S3C_IICSTAT_MASTER_TX) |
	    S3C_IICSTAT_TXRX_ENABLE;
}

/* Seven-bit slave address byte, including the read/write bit. */
static inline uint8_t
exynos7904_s3c_i2c_address_byte(uint8_t address, bool read)
{
	return (uint8_t)((address << 1) | (read ? 1u : 0u));
}

#endif /* _HAKIOS_EXYNOS7904_S3C_I2C_H_ */
