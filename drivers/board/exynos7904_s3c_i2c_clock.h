/*
 * Clock-divider calculation for the Exynos 7904 S3C-compatible I2C controller.
 *
 * This follows s3c24xx_i2c_calcdivisor() and s3c24xx_i2c_clockrate() in the
 * Samsung gta3xlwifi kernel. The source clock must be supplied by the real
 * clock framework; this helper does not guess its rate or enable the QCH.
 */
#ifndef _HAKIOS_EXYNOS7904_S3C_I2C_CLOCK_H_
#define _HAKIOS_EXYNOS7904_S3C_I2C_CLOCK_H_

#include <stdbool.h>
#include <stdint.h>

#include "exynos7904_s3c_i2c.h"

struct exynos7904_s3c_i2c_clock {
	uint32_t iiccon;
	uint32_t iiclc;
	uint32_t actual_hz;
	uint16_t divider;
	uint8_t scale;
};

/*
 * The Samsung driver works in kHz, uses a 16 (or 512) prescaler, then a
 * 1..17 scale. SDA delay is expressed in ns by the device tree property.
 * Returns false for clocks/rates the controller cannot produce.
 */
static inline bool
exynos7904_s3c_i2c_clock_config(uint32_t source_hz, uint32_t wanted_hz,
    uint32_t sda_delay_ns, bool filter, struct exynos7904_s3c_i2c_clock *out)
{
	uint64_t source_khz, wanted_khz, quotient, scale, divider;
	uint64_t actual_khz, delay;

	if (out == 0 || source_hz < 1000u || wanted_hz < 1000u)
		return false;

	source_khz = source_hz / 1000u;
	wanted_khz = wanted_hz / 1000u;
	quotient = source_khz / wanted_khz;
	divider = quotient > 256u ? 512u : 16u;

	/* ceil(source / wanted / prescaler), as in the vendor driver */
	scale = (quotient + divider - 1u) / divider;
	if (scale == 0)
		scale = 1;
	if (scale > 17u)
		scale = 17u;

	actual_khz = source_khz / (scale * divider);
	if (actual_khz > wanted_khz || actual_khz == 0)
		return false;

	out->divider = (uint16_t)divider;
	out->scale = (uint8_t)scale;
	out->actual_hz = (uint32_t)(actual_khz * 1000u);
	out->iiccon = (uint32_t)(scale - 1u);
	if (divider == 512u)
		out->iiccon |= S3C_IICCON_TX_DIV_512;

	delay = ((source_khz * sda_delay_ns) + 999999u) / 1000000u;
	delay = (delay + 4u) / 5u;
	if (delay > 3u)
		delay = 3u;
	out->iiclc = (uint32_t)delay;
	if (filter)
		out->iiclc |= S3C_IICLC_FILTER_ENABLE;
	return true;
}

#endif /* _HAKIOS_EXYNOS7904_S3C_I2C_CLOCK_H_ */
