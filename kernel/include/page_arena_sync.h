#ifndef GENESIS_PAGE_ARENA_SYNC_H
#define GENESIS_PAGE_ARENA_SYNC_H
#include <stdatomic.h>
#include "page_arena.h"
/* Host-side try-lock facade. Initialize before publishing, never reinitialize
 * while accessible. Do not bypass the facade or access backing bytes directly.
 * BUSY means no operation was performed. No interrupt/SMP kernel contract. */
typedef enum { GENESIS_ARENA_OK, GENESIS_ARENA_BUSY, GENESIS_ARENA_REJECTED } genesis_arena_result_t;
typedef struct {
    atomic_bool gate;
    genesis_page_arena_t arena;
} genesis_page_arena_sync_t;
typedef struct { size_t live, free_pages; } genesis_arena_stats_t;
bool genesis_page_arena_sync_init(genesis_page_arena_sync_t *s, const genesis_memory_plan_t *plan,
    uint64_t epoch, uint8_t *bytes, size_t length);
genesis_arena_result_t genesis_page_arena_sync_take(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t *out);
genesis_arena_result_t genesis_page_arena_sync_release(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease);
genesis_arena_result_t genesis_page_arena_sync_read(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, uint8_t *out, size_t count);
genesis_arena_result_t genesis_page_arena_sync_write(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, const uint8_t *in, size_t count);
genesis_arena_result_t genesis_page_arena_sync_stats(genesis_page_arena_sync_t *s, genesis_arena_stats_t *out);
#endif
