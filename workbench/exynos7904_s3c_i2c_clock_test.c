#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "drivers/board/exynos7904_s3c_i2c_clock.h"

int
main(void)
{
	struct exynos7904_s3c_i2c_clock c;

	memset(&c, 0, sizeof(c));
	assert(exynos7904_s3c_i2c_clock_config(19200000, 400000, 100, false, &c));
	assert(c.divider == 16 && c.scale == 3 && c.actual_hz == 400000);
	assert(c.iiccon == 2 && c.iiclc == 1);

	assert(exynos7904_s3c_i2c_clock_config(19200000, 100000, 100, true, &c));
	assert(c.divider == 16 && c.scale == 12 && c.actual_hz == 100000);
	assert(c.iiccon == 11 && c.iiclc == (1u | S3C_IICLC_FILTER_ENABLE));

	assert(exynos7904_s3c_i2c_clock_config(19200000, 10000, 0, false, &c));
	assert(c.divider == 512 && c.scale == 4 && c.actual_hz == 9000);

	assert(!exynos7904_s3c_i2c_clock_config(19200000, 20000000, 0, false, &c));
	assert(!exynos7904_s3c_i2c_clock_config(0, 400000, 0, false, &c));
	assert(!exynos7904_s3c_i2c_clock_config(19200000, 0, 0, false, &c));
	assert(!exynos7904_s3c_i2c_clock_config(19200000, 400000, 0, false, 0));

	puts("Exynos 7904 S3C I2C clock tests: ok");
	return 0;
}
