#ifndef GENESIS_PAGING_TREE_H
#define GENESIS_PAGING_TREE_H
#include <stddef.h>
#include "paging_codec.h"
#define GENESIS_TABLE_LIMIT 32u
/* Offline, caller-owned storage. Synthetic table addresses are not pointers.
 * Serialize calls; do not modify or copy a live tree. No hardware activation. */
typedef struct {
    uint64_t base;
    unsigned bits;
    uint8_t level[GENESIS_TABLE_LIMIT];
    uint64_t entries[GENESIS_TABLE_LIMIT][512];
} genesis_paging_tree_t;
bool genesis_paging_tree_init(genesis_paging_tree_t *t, unsigned bits, uint64_t base);
bool genesis_paging_tree_map(genesis_paging_tree_t *t, uint64_t va, uint64_t pa, unsigned permissions);
bool genesis_paging_tree_translate(const genesis_paging_tree_t *t, uint64_t va, uint64_t *pa, unsigned *permissions);
bool genesis_paging_tree_unmap(genesis_paging_tree_t *t, uint64_t va);
size_t genesis_paging_tree_tables(const genesis_paging_tree_t *t);
#endif
