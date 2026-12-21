#ifndef GENESIS_PAGED_ARENA_H
#define GENESIS_PAGED_ARENA_H
#include "paging_tree.h"
#include "page_arena.h"
/* Single offline address space. Caller owns the exclusive table reservation,
 * serializes all calls and never bypasses the facade. No real MMU or pointers
 * derived from physical addresses. Inputs and outputs must not alias state. */
typedef struct {
    genesis_paging_tree_t tree;
    genesis_page_arena_t arena;
    uint64_t owner;
} genesis_paged_arena_t;
bool genesis_paged_arena_init(genesis_paged_arena_t *s, const genesis_memory_plan_t *plan,
    unsigned bits, uint64_t table_base, uint64_t owner, uint64_t epoch, uint8_t *bytes, size_t length);
bool genesis_paged_arena_map(genesis_paged_arena_t *s, uint64_t va, unsigned permissions,
    const uint8_t *initial, size_t count);
bool genesis_paged_arena_unmap(genesis_paged_arena_t *s, uint64_t va);
bool genesis_paged_arena_read(const genesis_paged_arena_t *s, uint64_t va, uint8_t *out, size_t count);
bool genesis_paged_arena_write(genesis_paged_arena_t *s, uint64_t va, const uint8_t *in, size_t count);
#endif
