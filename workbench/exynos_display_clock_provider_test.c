#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../drivers/board/exynos_display_clock_provider.h"

struct fake_clock_provider {
    uint32_t acquired[8];
    uint32_t released[8];
    unsigned int acquire_calls;
    unsigned int release_calls;
    unsigned int fail_on_call;
};

static bool fake_acquire(void *context, uint32_t clock_id)
{
    struct fake_clock_provider *fake = context;
    unsigned int call = fake->acquire_calls++;

    if (call < 8u)
        fake->acquired[call] = clock_id;

    return fake->fail_on_call == 0u ||
           fake->acquire_calls != fake->fail_on_call;
}

static void fake_release(void *context, uint32_t clock_id)
{
    struct fake_clock_provider *fake = context;
    unsigned int call = fake->release_calls++;

    if (call < 8u)
        fake->released[call] = clock_id;
}

static void successful_acquire_and_release(void)
{
    struct fake_clock_provider fake = { {0}, {0}, 0u, 0u, 0u };
    const struct exynos_display_clock_provider provider = {
        &fake, fake_acquire, fake_release
    };
    struct exynos_display_clock_session session = { 0u, false };

    assert(exynos_display_clock_session_acquire(&provider, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_OK);
    assert(exynos_display_clock_session_ready(&session));
    assert(fake.acquire_calls == 5u);
    assert(fake.acquired[0] == EXYNOS7885_CLK_DISPAUD_BUS);
    assert(fake.acquired[1] == EXYNOS7885_CLK_SMMU_DPU);
    assert(fake.acquired[2] == EXYNOS7885_CLK_DPU_DPP);
    assert(fake.acquired[3] == EXYNOS7885_CLK_DPU_DMA);
    assert(fake.acquired[4] == EXYNOS7885_CLK_DPU_DECON0);

    assert(exynos_display_clock_session_acquire(&provider, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_BUSY);
    assert(fake.acquire_calls == 5u);

    assert(exynos_display_clock_session_release(&provider, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_OK);
    assert(exynos_display_clock_session_empty(&session));
    assert(fake.release_calls == 5u);
    assert(fake.released[0] == EXYNOS7885_CLK_DPU_DECON0);
    assert(fake.released[1] == EXYNOS7885_CLK_DPU_DMA);
    assert(fake.released[2] == EXYNOS7885_CLK_DPU_DPP);
    assert(fake.released[3] == EXYNOS7885_CLK_SMMU_DPU);
    assert(fake.released[4] == EXYNOS7885_CLK_DISPAUD_BUS);
}

static void failed_acquire_rolls_back_in_reverse(void)
{
    struct fake_clock_provider fake = { {0}, {0}, 0u, 0u, 3u };
    const struct exynos_display_clock_provider provider = {
        &fake, fake_acquire, fake_release
    };
    struct exynos_display_clock_session session = { 0u, false };

    assert(exynos_display_clock_session_acquire(&provider, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_FAILED);
    assert(exynos_display_clock_session_empty(&session));
    assert(fake.acquire_calls == 3u);
    assert(fake.release_calls == 2u);
    assert(fake.released[0] == EXYNOS7885_CLK_SMMU_DPU);
    assert(fake.released[1] == EXYNOS7885_CLK_DISPAUD_BUS);
}

static void invalid_provider_is_rejected_without_calls(void)
{
    struct fake_clock_provider fake = { {0}, {0}, 0u, 0u, 0u };
    const struct exynos_display_clock_provider no_release = {
        &fake, fake_acquire, NULL
    };
    struct exynos_display_clock_session session = { 0u, false };

    assert(exynos_display_clock_session_acquire(&no_release, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_BAD_ARGUMENT);
    assert(fake.acquire_calls == 0u);
    assert(fake.release_calls == 0u);
    assert(exynos_display_clock_session_release(NULL, &session) ==
           EXYNOS_DISPLAY_CLOCK_ACQUIRE_BAD_ARGUMENT);
}

int main(void)
{
    successful_acquire_and_release();
    failed_acquire_rolls_back_in_reverse();
    invalid_provider_is_rejected_without_calls();
    puts("SM-T510 display clock provider: 3 scenarios passed");
    return 0;
}
