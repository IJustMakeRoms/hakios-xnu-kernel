/*
 * Exynos SYSMMU v7 board session for the SM-T510 display path.
 *
 * Owns page-table backing memory and stages PT_BASE_PPN. It deliberately does
 * not enable translation: stream routing, secure-world ownership, DPU fault
 * handling and a real framebuffer IOVA must be supplied by the board layer.
 */
#ifndef HAKIOS_EXYNOS_SYSMMU_V7_SESSION_H
#define HAKIOS_EXYNOS_SYSMMU_V7_SESSION_H

#include <stdbool.h>
#include <stdint.h>
#include "exynos_sysmmu_v7_attach.h"

struct exynos_sysmmu_v7_session {
    struct exynos_sysmmu_v7_io io;
    struct exynos_sysmmu_v7_tables tables;
    bool register_ownership_confirmed;
    bool page_table_staged;
    bool translation_enabled;
};

static inline bool
exynos_sysmmu_v7_session_ready(
    const struct exynos_sysmmu_v7_session *session)
{
    return session != NULL &&
           session->register_ownership_confirmed &&
           session->page_table_staged &&
           !session->translation_enabled &&
           session->tables.l1 != NULL;
}

/*
 * Caller supplies an already mapped SYSMMU register window and confirms
 * exclusive register ownership. The controller remains disabled on success.
 */
static inline bool
exynos_sysmmu_v7_session_prepare(
    struct exynos_sysmmu_v7_session *session,
    const struct exynos_sysmmu_v7_io *io,
    bool register_ownership_confirmed,
    void (*clean)(void *address, size_t length))
{
    if (session == NULL || io == NULL || !register_ownership_confirmed ||
        !exynos_sysmmu_v7_io_valid(io) || clean == NULL)
        return false;

    *session = (struct exynos_sysmmu_v7_session){0};
    session->io = *io;
    session->register_ownership_confirmed = true;

    if (!exynos_sysmmu_v7_tables_init(&session->tables, clean))
        return false;

    if (!exynos_sysmmu_v7_stage_page_table(&session->io,
                                            &session->tables)) {
        exynos_sysmmu_v7_tables_destroy(&session->tables);
        session->register_ownership_confirmed = false;
        return false;
    }

    session->page_table_staged = true;
    return true;
}

/* Map/unmap while still blocked; hardware activation is a separate operation. */
static inline bool
exynos_sysmmu_v7_session_map_page(
    struct exynos_sysmmu_v7_session *session,
    uint32_t iova, uint64_t physical, bool shareable)
{
    if (!exynos_sysmmu_v7_session_ready(session))
        return false;
    return exynos_sysmmu_v7_map_page(&session->tables, iova,
                                      physical, shareable);
}

static inline bool
exynos_sysmmu_v7_session_unmap_page(
    struct exynos_sysmmu_v7_session *session, uint32_t iova)
{
    if (!exynos_sysmmu_v7_session_ready(session))
        return false;
    return exynos_sysmmu_v7_unmap_page(&session->tables, iova);
}

/*
 * Destroy only after the caller has independently blocked and detached the
 * controller. This helper never frees memory from a live translation context.
 */
static inline bool
exynos_sysmmu_v7_session_destroy(
    struct exynos_sysmmu_v7_session *session,
    bool controller_blocked_and_detached)
{
    if (session == NULL || !controller_blocked_and_detached ||
        session->translation_enabled)
        return false;

    if (exynos_sysmmu_v7_io_valid(&session->io) &&
        !exynos_sysmmu_v7_control(&session->io, false))
        return false;

    exynos_sysmmu_v7_tables_destroy(&session->tables);
    session->page_table_staged = false;
    session->register_ownership_confirmed = false;
    return true;
}

#endif /* HAKIOS_EXYNOS_SYSMMU_V7_SESSION_H */
