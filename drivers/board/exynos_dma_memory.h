/*
 * C interface to XNU's physically-contiguous IOKit DMA memory allocator.
 * The opaque handle owns the IOBufferMemoryDescriptor until explicitly freed.
 */
#ifndef HAKIOS_EXYNOS_DMA_MEMORY_H
#define HAKIOS_EXYNOS_DMA_MEMORY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void *hakios_exynos_dma_alloc(uint64_t size, uint64_t alignment,
    uint64_t *physical, void **virtual_address);
void hakios_exynos_dma_free(void *handle);

#ifdef __cplusplus
}
#endif

#endif
