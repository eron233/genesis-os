#ifndef GENESIS_PAGE_LEASES_H
#define GENESIS_PAGE_LEASES_H
#include "memory_plan.h"
#define GENESIS_LEASE_MAX 256u
/* Host-only bookkeeping. One live instance per plan; caller serializes access,
 * supplies trusted owner IDs, and never aliases inputs/outputs with pool state. */
typedef struct { uint64_t address, owner, generation; } genesis_page_lease_t;
typedef struct {
    uint64_t base, generation;
    size_t pages, free_pages, live, cursor;
    uint64_t free_bits[GENESIS_PLAN_MAX_PAGES / 64u];
    genesis_page_lease_t leases[GENESIS_LEASE_MAX];
} genesis_page_leases_t;
bool genesis_page_leases_init(genesis_page_leases_t *pool, const genesis_memory_plan_t *plan);
bool genesis_page_lease_take(genesis_page_leases_t *pool, uint64_t owner, genesis_page_lease_t *out);
bool genesis_page_lease_release(genesis_page_leases_t *pool, uint64_t owner, genesis_page_lease_t lease);
#endif
