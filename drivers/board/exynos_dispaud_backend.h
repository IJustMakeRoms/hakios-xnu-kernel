/*
 * Exynos 7885 DISPAUD transition coordinator.
 *
 * The vendor generic power-domain driver's ordering is:
 *   power-on: CAL domain-on, then secure peri_restore(resource)
 *   power-off: secure peri_save(resource), then CAL domain-off
 *
 * DISPAUD's PD_OK_AUD guard prevents shutdown while ABOX is active or a test
 * CP call is active. The injected can_power_down callback must also account
 * for every other user of the shared domain. Callbacks are platform-specific;
 * this file performs no SMC, MMIO or raw hardware access itself.
 *
 * The controller is shared by all local DISPAUD clients. Its lock callbacks
 * must serialize the lease count and every transition.
 */
#ifndef HAKIOS_EXYNOS_DISPAUD_BACKEND_H
#define HAKIOS_EXYNOS_DISPAUD_BACKEND_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_display_power_provider.h"

#define EXYNOS_DISPAUD_SECURE_SAVE       0u
#define EXYNOS_DISPAUD_SECURE_RESTORE    1u

#define EXYNOS_DISPAUD_BACKEND_OK             0
#define EXYNOS_DISPAUD_BACKEND_BAD_ARGUMENT  -1
#define EXYNOS_DISPAUD_BACKEND_BUSY          -2
#define EXYNOS_DISPAUD_BACKEND_FAILED        -3

struct exynos_dispaud_backend_ops {
    void (*lock)(void *context);
    void (*unlock)(void *context);
    bool (*is_powered)(void *context, uint32_t cal_id, bool *powered);
    bool (*set_powered)(void *context, uint32_t cal_id, bool powered);
    bool (*secure_peripheral)(void *context, uint32_t action,
                              uint32_t secure_resource);
    bool (*can_power_down)(void *context, uint32_t policy);
};

struct exynos_dispaud_backend {
    const struct exynos_dispaud_backend_ops *ops;
    void *context;
    uint32_t leases;
    bool secure_restore_needed;
};

struct exynos_dispaud_backend_session {
    bool active;
};

static inline bool
exynos_dispaud_backend_valid(
    const struct exynos_dispaud_backend *backend)
{
    const struct exynos_dispaud_backend_ops *ops;

    if (!backend || !backend->ops)
        return false;
    ops = backend->ops;
    return ops->lock && ops->unlock && ops->is_powered &&
           ops->set_powered && ops->secure_peripheral &&
           ops->can_power_down;
}

static inline int
exynos_dispaud_backend_acquire(
    struct exynos_dispaud_backend *backend,
    struct exynos_dispaud_backend_session *session)
{
    const struct exynos_dispaud_backend_ops *ops;
    bool powered = false;

    if (!exynos_dispaud_backend_valid(backend) || !session)
        return EXYNOS_DISPAUD_BACKEND_BAD_ARGUMENT;
    if (session->active)
        return EXYNOS_DISPAUD_BACKEND_BUSY;

    ops = backend->ops;
    ops->lock(backend->context);

    if (backend->leases == UINT32_MAX) {
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_BUSY;
    }

    if (backend->leases == 0u) {
        if (!ops->is_powered(backend->context,
                             EXYNOS7904_DISPAUD_CAL_ID, &powered)) {
            ops->unlock(backend->context);
            return EXYNOS_DISPAUD_BACKEND_FAILED;
        }

        if (!powered) {
            if (!ops->set_powered(backend->context,
                                  EXYNOS7904_DISPAUD_CAL_ID, true)) {
                ops->unlock(backend->context);
                return EXYNOS_DISPAUD_BACKEND_FAILED;
            }
            backend->secure_restore_needed = true;
        }

        if (backend->secure_restore_needed) {
            if (!ops->secure_peripheral(backend->context,
                    EXYNOS_DISPAUD_SECURE_RESTORE,
                    EXYNOS7904_DISPAUD_NEED_SMC)) {
                ops->unlock(backend->context);
                return EXYNOS_DISPAUD_BACKEND_FAILED;
            }
            backend->secure_restore_needed = false;
        }
    }

    ++backend->leases;
    session->active = true;
    ops->unlock(backend->context);
    return EXYNOS_DISPAUD_BACKEND_OK;
}

static inline int
exynos_dispaud_backend_release(
    struct exynos_dispaud_backend *backend,
    struct exynos_dispaud_backend_session *session)
{
    const struct exynos_dispaud_backend_ops *ops;

    if (!exynos_dispaud_backend_valid(backend) || !session)
        return EXYNOS_DISPAUD_BACKEND_BAD_ARGUMENT;
    if (!session->active)
        return EXYNOS_DISPAUD_BACKEND_BUSY;

    ops = backend->ops;
    ops->lock(backend->context);

    if (backend->leases == 0u) {
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_FAILED;
    }

    if (backend->leases > 1u) {
        --backend->leases;
        session->active = false;
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_OK;
    }

    /*
     * Drop this client's lease without taking the shared domain down when
     * ABOX, a test CP call, or any other domain client still needs it.
     */
    if (backend->secure_restore_needed) {
        if (!ops->secure_peripheral(backend->context,
                EXYNOS_DISPAUD_SECURE_RESTORE,
                EXYNOS7904_DISPAUD_NEED_SMC)) {
            ops->unlock(backend->context);
            return EXYNOS_DISPAUD_BACKEND_FAILED;
        }
        backend->secure_restore_needed = false;
    }

    if (!ops->can_power_down(backend->context,
                             EXYNOS7904_DISPAUD_POWER_DOWN_POLICY)) {
        backend->leases = 0u;
        session->active = false;
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_OK;
    }

    if (!ops->secure_peripheral(backend->context,
            EXYNOS_DISPAUD_SECURE_SAVE, EXYNOS7904_DISPAUD_NEED_SMC)) {
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_FAILED;
    }

    if (!ops->set_powered(backend->context,
                          EXYNOS7904_DISPAUD_CAL_ID, false)) {
        /*
         * CAL refused the transition. Restore secure peripheral state and
         * retain the lease so the caller can retry release safely.
         */
        if (!ops->secure_peripheral(backend->context,
                EXYNOS_DISPAUD_SECURE_RESTORE,
                EXYNOS7904_DISPAUD_NEED_SMC))
            backend->secure_restore_needed = true;
        ops->unlock(backend->context);
        return EXYNOS_DISPAUD_BACKEND_FAILED;
    }

    backend->leases = 0u;
    backend->secure_restore_needed = false;
    session->active = false;
    ops->unlock(backend->context);
    return EXYNOS_DISPAUD_BACKEND_OK;
}

#endif /* HAKIOS_EXYNOS_DISPAUD_BACKEND_H */
