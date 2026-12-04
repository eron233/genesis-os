#ifndef GENESIS_FRAME_POOL_H
#define GENESIS_FRAME_POOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define GENESIS_FRAME_SIZE UINT64_C(4096)
#define GENESIS_FRAME_POOL_MAX 64u

/* Prototype over an externally validated arena. Not a physical memory manager. */
typedef struct {
    uint64_t base;
    uint64_t taken;
    size_t pages;
} genesis_frame_pool_t;

bool genesis_frame_pool_init(genesis_frame_pool_t *pool, uint64_t base, size_t pages);
bool genesis_frame_pool_take(genesis_frame_pool_t *pool, uint64_t *out);
bool genesis_frame_pool_release(genesis_frame_pool_t *pool, uint64_t address);
/* Boot-only probe over four pages owned by the kernel image. */
bool genesis_frame_pool_boot_selfcheck(void);
#endif
