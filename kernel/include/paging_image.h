#ifndef GENESIS_PAGING_IMAGE_H
#define GENESIS_PAGING_IMAGE_H
#include "paging_pool.h"
#define GENESIS_PAGING_IMAGE_BYTES (GENESIS_POOL_TABLES*4096u)
/* Offline snapshot of one root. All buffers must be disjoint; caller must
 * serialize access. The image is not an installable kernel page table. */
bool genesis_paging_image_export(const genesis_paging_pool_t *pool,size_t root,
    uint8_t *bytes,size_t length,uint64_t *root_address);
#endif
