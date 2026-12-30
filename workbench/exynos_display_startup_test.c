#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_display_startup.h"

static void power_domain_metadata_test(void)
{
    const struct exynos_dispaud_power_descriptor desc = {
        EXYNOS7904_PMU_SYSTEM_BASE,
        EXYNOS7904_DISPAUD_CONFIGURATION_OFFSET,
        EXYNOS7904_DISPAUD_STATUS_OFFSET,
        EXYNOS7904_DISPAUD_STATUS_MASK,
        EXYNOS7904_DISPAUD_POWERED_VALUE
    };
    struct exynos_dispaud_power_descriptor bad = desc;

    assert(exynos_dispaud_power_descriptor_valid(&desc));
    assert(exynos_dispaud_status_is_powered(0x0fu));
    assert(!exynos_dispaud_status_is_powered(0x00u));
    bad.status_offset += 4u;
    assert(!exynos_dispaud_power_descriptor_valid(&bad));
    assert(EXYNOS7904_DISPAUD_SHARED_WITH_ABOX == 1u);
    assert(EXYNOS7904_DISPLAY_MAY_POWER_OFF_DISPAUD == 0u);
}

static void clock_dependency_test(void)
{
    const uint32_t bus = EXYNOS_DISPLAY_CLK_BUS_READY;
    const uint32_t smmu = EXYNOS_DISPLAY_CLK_SMMU_READY;
    const uint32_t dpp = EXYNOS_DISPLAY_CLK_DPP_READY;
    const uint32_t dma = EXYNOS_DISPLAY_CLK_DMA_READY;
    const uint32_t decon = EXYNOS_DISPLAY_CLK_DECON_READY;

    assert(EXYNOS7885_CLK_DPU_DPP == 208u);
    assert(EXYNOS7885_CLK_DPU_DMA == 209u);
    assert(EXYNOS7885_CLK_DPU_DECON0 == 210u);
    assert(EXYNOS7885_CLK_SMMU_DPU == 212u);
    assert(EXYNOS7885_CLK_DISPAUD_BUS == 218u);

    assert(exynos_display_clock_dependencies_valid(0u));
    assert(!exynos_display_clock_dependencies_valid(dpp));
    assert(!exynos_display_clock_dependencies_valid(bus | dma));
    assert(exynos_display_clock_dependencies_valid(bus | smmu | dpp));
    assert(!exynos_display_clocks_ready(bus | smmu | dpp));
    assert(exynos_display_clocks_ready(bus | smmu | dpp | dma | decon));
    assert(!exynos_display_clock_dependencies_valid(1u << 31));
}

static struct exynos_display_startup_state good_state(void)
{
    static const struct exynos_sysmmu_v7_session ready_sysmmu_session = {\n        .register_ownership_confirmed = true,\n        .page_table_staged = true,\n        .tables = { .l1 = (exynos_sysmmu_pte_t *)(uintptr_t)1 }\n    };\n    static const struct exynos_display_clock_session ready_clock_session = {
        EXYNOS_DISPLAY_CLK_REQUIRED, true
    };
    static const struct exynos_display_power_session ready_power_session = {
        true
    };
    static const struct exynos_dphy_session ready_dphy_session = {
        true, true, true
    };
    struct exynos_display_startup_state state = {
        .matching_board = true,
        .framebuffer_handover_valid = true,
        .register_ownership_confirmed = true,
        .mmio_mapped = true,
        .power_session = &ready_power_session,
        .sysmmu_session = &ready_sysmmu_session,
        .clock_session = &ready_clock_session,
        .dphy_session = &ready_dphy_session,
        .framebuffer_address = EXYNOS7904_FB_HANDOVER_BASE,
        .framebuffer_length =
            (uint64_t)EXYNOS_HX8279D_WIDTH * 4u *
            EXYNOS_HX8279D_HEIGHT,
        .framebuffer_stride = EXYNOS_HX8279D_WIDTH * 4u
    };
    return state;
}

static void startup_is_fail_closed_test(void)
{
    struct exynos_display_startup_state state = good_state();
    assert(exynos_display_startup_may_program(&state));

#define MUST_REFUSE(field, value) do { \
    struct exynos_display_startup_state bad = good_state(); \
    bad.field = (value); \
    assert(!exynos_display_startup_may_program(&bad)); \
} while (0)

    MUST_REFUSE(matching_board, false);
    MUST_REFUSE(framebuffer_handover_valid, false);
    MUST_REFUSE(register_ownership_confirmed, false);
    MUST_REFUSE(mmio_mapped, false);
    MUST_REFUSE(power_session, NULL);
    {
        static const struct exynos_display_power_session inactive_power = {
            false
        };
        struct exynos_display_startup_state bad = good_state();
        bad.power_session = &inactive_power;
        assert(!exynos_display_startup_may_program(&bad));
    }
    MUST_REFUSE(sysmmu_session, NULL);
    MUST_REFUSE(clock_session, NULL);
    MUST_REFUSE(dphy_session, NULL);
    MUST_REFUSE(framebuffer_length, 1u);
    MUST_REFUSE(framebuffer_stride, 1u);
#undef MUST_REFUSE

    assert(!exynos_display_startup_may_program(NULL));
}

int main(void)
{
    power_domain_metadata_test();
    clock_dependency_test();
    startup_is_fail_closed_test();
    puts("SM-T510 display startup: 3 scenarios passed");
    return 0;
}
