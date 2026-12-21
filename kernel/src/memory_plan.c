#include "memory_plan.h"

static bool ranges_valid(const genesis_plan_range_t *r, size_t n) {
    if (n > GENESIS_PLAN_MAX_RANGES || (n && !r)) return false;
    for (size_t i = 0; i < n; ++i) if (r[i].begin >= r[i].end) return false;
    return true;
}

static void apply(genesis_memory_plan_t *p, genesis_plan_range_t r,
                  genesis_plan_range_t window, bool allow) {
    uint64_t begin = r.begin > window.begin ? r.begin : window.begin;
    uint64_t end = r.end < window.end ? r.end : window.end;
    if (begin >= end) return;
    begin -= window.begin;
    end -= window.begin;
    /* Usable: only entire pages. Reserved: every page touched by any byte. */
    size_t first = (size_t)((begin + (allow ? GENESIS_PLAN_PAGE - 1u : 0u)) / GENESIS_PLAN_PAGE);
    size_t last = (size_t)((end + (allow ? 0u : GENESIS_PLAN_PAGE - 1u)) / GENESIS_PLAN_PAGE);
    for (size_t i = first; i < last; ++i) {
        const uint64_t bit = UINT64_C(1) << (i % 64u);
        uint64_t *word = &p->bitmap[i / 64u];
        if (allow && !(*word & bit)) { *word |= bit; ++p->available; }
        if (!allow && (*word & bit)) { *word &= ~bit; --p->available; }
    }
}

bool genesis_memory_plan_build(genesis_memory_plan_t *out, genesis_plan_range_t window,
    const genesis_plan_range_t *usable, size_t usable_count,
    const genesis_plan_range_t *reserved, size_t reserved_count) {
    if (!out || !window.begin || window.begin >= window.end ||
        window.begin % GENESIS_PLAN_PAGE || window.end % GENESIS_PLAN_PAGE ||
        window.end - window.begin > GENESIS_PLAN_PAGE * GENESIS_PLAN_MAX_PAGES ||
        !ranges_valid(usable, usable_count) || !ranges_valid(reserved, reserved_count)) return false;
    /* Inputs must not alias out. All validation precedes any output mutation. */
    out->base = window.begin;
    out->pages = (size_t)((window.end - window.begin) / GENESIS_PLAN_PAGE);
    out->available = 0;
    for (size_t i = 0; i < GENESIS_PLAN_MAX_PAGES / 64u; ++i) out->bitmap[i] = 0;
    for (size_t i = 0; i < usable_count; ++i) apply(out, usable[i], window, true);
    for (size_t i = 0; i < reserved_count; ++i) apply(out, reserved[i], window, false);
    return true;
}

bool genesis_memory_plan_contains(const genesis_memory_plan_t *plan, uint64_t address) {
    if (!plan || !plan->base || plan->base % GENESIS_PLAN_PAGE ||
        plan->pages > GENESIS_PLAN_MAX_PAGES || address < plan->base || address % GENESIS_PLAN_PAGE) return false;
    const uint64_t i = (address - plan->base) / GENESIS_PLAN_PAGE;
    return i < plan->pages && (plan->bitmap[i / 64u] & (UINT64_C(1) << (i % 64u))) != 0;
}
