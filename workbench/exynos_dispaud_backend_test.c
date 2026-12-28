#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "../drivers/board/exynos_dispaud_backend.h"

struct fake_backend {
    bool powered;
    bool can_power_down;
    bool fail_restore;
    bool fail_save;
    bool fail_power_off;
    char events[32];
    unsigned int event_count;
    unsigned int locks;
    unsigned int unlocks;
};

static void record(struct fake_backend *fake, char event)
{
    assert(fake->event_count < sizeof(fake->events));
    fake->events[fake->event_count++] = event;
}

static void fake_lock(void *context)
{
    struct fake_backend *fake = context;
    fake->locks++;
}

static void fake_unlock(void *context)
{
    struct fake_backend *fake = context;
    fake->unlocks++;
}

static bool fake_is_powered(void *context, uint32_t cal_id, bool *powered)
{
    struct fake_backend *fake = context;
    assert(cal_id == EXYNOS7904_DISPAUD_CAL_ID);
    *powered = fake->powered;
    record(fake, 'Q');
    return true;
}

static bool fake_set_powered(void *context, uint32_t cal_id, bool powered)
{
    struct fake_backend *fake = context;
    assert(cal_id == EXYNOS7904_DISPAUD_CAL_ID);
    record(fake, powered ? 'P' : 'p');

    if (!powered && fake->fail_power_off)
        return false;

    fake->powered = powered;
    return true;
}

static bool fake_secure_peripheral(void *context, uint32_t action,
                                   uint32_t resource)
{
    struct fake_backend *fake = context;
    assert(resource == EXYNOS7904_DISPAUD_NEED_SMC);

    if (action == EXYNOS_DISPAUD_SECURE_RESTORE) {
        record(fake, 'R');
        return !fake->fail_restore;
    }

    assert(action == EXYNOS_DISPAUD_SECURE_SAVE);
    record(fake, 'S');
    return !fake->fail_save;
}

static bool fake_can_power_down(void *context, uint32_t policy)
{
    struct fake_backend *fake = context;
    assert(policy == EXYNOS7904_DISPAUD_POWER_DOWN_POLICY);
    record(fake, 'C');
    return fake->can_power_down;
}

static struct exynos_dispaud_backend_ops make_ops(void)
{
    const struct exynos_dispaud_backend_ops ops = {
        fake_lock, fake_unlock, fake_is_powered, fake_set_powered,
        fake_secure_peripheral, fake_can_power_down
    };
    return ops;
}

static void shared_leases_power_on_once_and_shutdown_in_vendor_order(void)
{
    struct fake_backend fake = { false, true, false, false, false,
                                 {0}, 0u, 0u, 0u };
    const struct exynos_dispaud_backend_ops ops = make_ops();
    struct exynos_dispaud_backend backend = { &ops, &fake, 0u, false };
    struct exynos_dispaud_backend_session first = { false };
    struct exynos_dispaud_backend_session second = { false };

    assert(exynos_dispaud_backend_acquire(&backend, &first) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(first.active && backend.leases == 1u && fake.powered);
    assert(fake.events[0] == 'Q');
    assert(fake.events[1] == 'P');
    assert(fake.events[2] == 'R');

    assert(exynos_dispaud_backend_acquire(&backend, &second) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(backend.leases == 2u);
    assert(fake.event_count == 3u);

    assert(exynos_dispaud_backend_release(&backend, &first) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(!first.active && backend.leases == 1u);
    assert(fake.event_count == 3u);

    assert(exynos_dispaud_backend_release(&backend, &second) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(!second.active && backend.leases == 0u && !fake.powered);
    assert(fake.events[3] == 'C');
    assert(fake.events[4] == 'S');
    assert(fake.events[5] == 'p');
    assert(fake.locks == fake.unlocks);
}

static void shared_client_guard_keeps_domain_on(void)
{
    struct fake_backend fake = { false, false, false, false, false,
                                 {0}, 0u, 0u, 0u };
    const struct exynos_dispaud_backend_ops ops = make_ops();
    struct exynos_dispaud_backend backend = { &ops, &fake, 0u, false };
    struct exynos_dispaud_backend_session session = { false };

    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(exynos_dispaud_backend_release(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(!session.active && backend.leases == 0u);
    assert(fake.powered);
    assert(fake.event_count == 4u);
    assert(fake.events[3] == 'C');
}

static void failed_restore_is_retried_before_session_granted(void)
{
    struct fake_backend fake = { false, false, true, false, false,
                                 {0}, 0u, 0u, 0u };
    const struct exynos_dispaud_backend_ops ops = make_ops();
    struct exynos_dispaud_backend backend = { &ops, &fake, 0u, false };
    struct exynos_dispaud_backend_session session = { false };

    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_FAILED);
    assert(fake.powered && backend.secure_restore_needed);
    assert(!session.active && backend.leases == 0u);

    fake.fail_restore = false;
    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(session.active && !backend.secure_restore_needed);
    assert(fake.events[1] == 'P');
    assert(fake.events[2] == 'R');
    assert(fake.events[4] == 'R');
}

static void failed_power_off_restores_secure_state_and_keeps_lease(void)
{
    struct fake_backend fake = { false, true, false, false, true,
                                 {0}, 0u, 0u, 0u };
    const struct exynos_dispaud_backend_ops ops = make_ops();
    struct exynos_dispaud_backend backend = { &ops, &fake, 0u, false };
    struct exynos_dispaud_backend_session session = { false };

    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(exynos_dispaud_backend_release(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_FAILED);
    assert(session.active && backend.leases == 1u && fake.powered);
    assert(fake.events[fake.event_count - 1u] == 'R');

    fake.fail_power_off = false;
    assert(exynos_dispaud_backend_release(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(!session.active && backend.leases == 0u && !fake.powered);
}

static void arguments_and_duplicate_operations_are_checked(void)
{
    struct fake_backend fake = { true, false, false, false, false,
                                 {0}, 0u, 0u, 0u };
    const struct exynos_dispaud_backend_ops ops = make_ops();
    struct exynos_dispaud_backend backend = { &ops, &fake, 0u, false };
    struct exynos_dispaud_backend_session session = { false };

    assert(exynos_dispaud_backend_acquire(NULL, &session) ==
           EXYNOS_DISPAUD_BACKEND_BAD_ARGUMENT);
    assert(exynos_dispaud_backend_acquire(&backend, NULL) ==
           EXYNOS_DISPAUD_BACKEND_BAD_ARGUMENT);
    assert(exynos_dispaud_backend_release(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_BUSY);
    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_OK);
    assert(exynos_dispaud_backend_acquire(&backend, &session) ==
           EXYNOS_DISPAUD_BACKEND_BUSY);
}

int main(void)
{
    shared_leases_power_on_once_and_shutdown_in_vendor_order();
    shared_client_guard_keeps_domain_on();
    failed_restore_is_retried_before_session_granted();
    failed_power_off_restores_secure_state_and_keeps_lease();
    arguments_and_duplicate_operations_are_checked();
    puts("SM-T510 DISPAUD secure backend: 5 scenarios passed");
    return 0;
}
