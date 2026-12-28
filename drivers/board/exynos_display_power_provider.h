/*
 * Shared DISPAUD power-domain lease for the SM-T510.
 *
 * The real Exynos provider is not implemented here. It must use Samsung's
 * CAL/generic-PM-domain path and the secure peripheral save/restore hooks.
 * This interface never writes PMU registers and never directly powers the
 * shared DISPAUD domain off.
 */
#ifndef HAKIOS_EXYNOS_DISPLAY_POWER_PROVIDER_H
#define HAKIOS_EXYNOS_DISPLAY_POWER_PROVIDER_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_power.h"

#define EXYNOS7904_DISPAUD_DOMAIN_BASE       0x11C84020u
#define EXYNOS7904_DISPAUD_DOMAIN_SIZE       0x20u
#define EXYNOS7904_DISPAUD_CAL_ID            0xB1380000u
#define EXYNOS7904_DISPAUD_NEED_SMC          0x148F0000u
#define EXYNOS7904_DISPAUD_POWER_DOWN_POLICY 0x1u /* PD_OK_AUD */

#define EXYNOS_DISPLAY_POWER_OK               0
#define EXYNOS_DISPLAY_POWER_BAD_ARGUMENT    -1
#define EXYNOS_DISPLAY_POWER_BUSY            -2
#define EXYNOS_DISPLAY_POWER_FAILED          -3

/*
 * Conservative form of the vendor PD_OK_AUD predicate:
 * when ABOX is built in, it must be idle, and no test CP call may be active.
 */
static inline bool
exynos_dispaud_power_down_allowed(bool abox_active, bool test_cp_call_active)
{
    return !abox_active && !test_cp_call_active;
}

struct exynos_display_power_provider {
    void *context;
    bool (*get)(void *context, uint32_t cal_id, uint32_t secure_resource);
    void (*put)(void *context, uint32_t cal_id, uint32_t secure_resource);
};

struct exynos_display_power_session {
    bool active;
};

/*
 * get() must acquire a reference to a provider-managed power domain. It must
 * not implement a private raw-register power sequence. put() drops this
 * client's reference only; domain-off policy belongs to the shared provider.
 *
 * The provider must account for the vendor's secure peri_restore/peri_save
 * hooks associated with need_smc=0x148F0000 and the ABOX activity guard.
 */
static inline bool
exynos_display_power_session_ready(
    const struct exynos_display_power_session *session)
{
    return session && session->active;
}

static inline int
exynos_display_power_session_get(
    const struct exynos_display_power_provider *provider,
    struct exynos_display_power_session *session)
{
    if (!provider || !provider->get || !provider->put || !session)
        return EXYNOS_DISPLAY_POWER_BAD_ARGUMENT;

    if (session->active)
        return EXYNOS_DISPLAY_POWER_BUSY;

    if (!provider->get(provider->context,
                       EXYNOS7904_DISPAUD_CAL_ID,
                       EXYNOS7904_DISPAUD_NEED_SMC))
        return EXYNOS_DISPLAY_POWER_FAILED;

    session->active = true;
    return EXYNOS_DISPLAY_POWER_OK;
}

static inline int
exynos_display_power_session_put(
    const struct exynos_display_power_provider *provider,
    struct exynos_display_power_session *session)
{
    if (!provider || !provider->put || !session)
        return EXYNOS_DISPLAY_POWER_BAD_ARGUMENT;

    if (!session->active)
        return EXYNOS_DISPLAY_POWER_BUSY;

    provider->put(provider->context,
                  EXYNOS7904_DISPAUD_CAL_ID,
                  EXYNOS7904_DISPAUD_NEED_SMC);
    session->active = false;
    return EXYNOS_DISPLAY_POWER_OK;
}

#endif /* HAKIOS_EXYNOS_DISPLAY_POWER_PROVIDER_H */
