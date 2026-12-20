#ifndef GENESIS_PAGED_SPACES_H
#define GENESIS_PAGED_SPACES_H
#include "paging_tree.h"
#include "page_arena.h"
#define GENESIS_PAGED_SPACES 4u
/* Offline model. Caller owns table reservations, serializes all operations,
 * supplies unique epochs and keeps all buffers disjoint. Never bypass facade. */
typedef struct { uint64_t epoch, id; } genesis_paged_id_t;
typedef struct { uint64_t id, va; genesis_page_lease_t lease; } genesis_paged_record_t;
typedef struct {
    genesis_page_arena_t arena;
    uint64_t epoch, next_id, ids[GENESIS_PAGED_SPACES];
    genesis_paging_tree_t trees[GENESIS_PAGED_SPACES];
    genesis_paged_record_t records[GENESIS_LEASE_MAX];
} genesis_paged_spaces_t;
bool genesis_paged_spaces_init(genesis_paged_spaces_t *s, const genesis_memory_plan_t *plan,
    unsigned bits, uint64_t table_base, uint64_t epoch, uint8_t *bytes, size_t length);
bool genesis_paged_spaces_create(genesis_paged_spaces_t *s, genesis_paged_id_t *out);
bool genesis_paged_spaces_destroy(genesis_paged_spaces_t *s, genesis_paged_id_t id);
bool genesis_paged_spaces_map(genesis_paged_spaces_t *s, genesis_paged_id_t id, uint64_t va,
    unsigned permissions, const uint8_t *initial, size_t count);
bool genesis_paged_spaces_unmap(genesis_paged_spaces_t *s, genesis_paged_id_t id, uint64_t va);
bool genesis_paged_spaces_read(const genesis_paged_spaces_t *s, genesis_paged_id_t id, uint64_t va, uint8_t *out, size_t count);
bool genesis_paged_spaces_write(genesis_paged_spaces_t *s, genesis_paged_id_t id, uint64_t va, const uint8_t *in, size_t count);
#endif
