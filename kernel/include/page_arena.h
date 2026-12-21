#ifndef GENESIS_PAGE_ARENA_H
#define GENESIS_PAGE_ARENA_H
#include "page_leases.h"
/* Controlled host buffer only. All calls serialized; the backing buffer,
 * arena and caller I/O buffers must be disjoint. No external access to backing
 * bytes while active. Trusted caller supplies unique epochs and owner IDs. */
typedef struct {
    genesis_page_leases_t pool;
    uint8_t *bytes;
    size_t length;
} genesis_page_arena_t;
bool genesis_page_arena_init(genesis_page_arena_t *a, const genesis_memory_plan_t *plan,
    uint64_t epoch, uint8_t *bytes, size_t length);
bool genesis_page_arena_take(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t *out);
bool genesis_page_arena_release(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease);
bool genesis_page_arena_read(const genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, uint8_t *out, size_t count);
bool genesis_page_arena_write(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, const uint8_t *in, size_t count);
#endif
