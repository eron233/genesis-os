#ifndef GENESIS_PAGING_POOL_H
#define GENESIS_PAGING_POOL_H
#include <stddef.h>
#include "paging_codec.h"
#define GENESIS_POOL_ROOTS 4u
#define GENESIS_POOL_TABLES 32u
/* Offline shared table storage. Root slots are fixed; auxiliary slots are
 * assigned on demand. Caller serializes all access and owns data frames. */
typedef struct {
    uint64_t base;
    unsigned bits;
    uint8_t level[GENESIS_POOL_TABLES], owner[GENESIS_POOL_TABLES];
    uint64_t entries[GENESIS_POOL_TABLES][512];
} genesis_paging_pool_t;
bool genesis_paging_pool_init(genesis_paging_pool_t *t,unsigned bits,uint64_t base);
bool genesis_paging_pool_open(genesis_paging_pool_t *t,size_t root);
bool genesis_paging_pool_close(genesis_paging_pool_t *t,size_t root);
bool genesis_paging_pool_map(genesis_paging_pool_t *t,size_t root,uint64_t va,uint64_t pa,unsigned permissions);
bool genesis_paging_pool_translate(const genesis_paging_pool_t *t,size_t root,uint64_t va,uint64_t *pa,unsigned *permissions);
bool genesis_paging_pool_unmap(genesis_paging_pool_t *t,size_t root,uint64_t va);
size_t genesis_paging_pool_used(const genesis_paging_pool_t *t);
#endif
