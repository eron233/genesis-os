#include "frame_pool.h"

bool genesis_frame_pool_init(genesis_frame_pool_t *pool, uint64_t base, size_t pages) {
    if (!pool || !base || base % GENESIS_FRAME_SIZE || !pages || pages > GENESIS_FRAME_POOL_MAX)
        return false;
    const uint64_t last_offset = pages * GENESIS_FRAME_SIZE - 1u;
    if (last_offset > UINT64_MAX - base) return false;
    *pool = (genesis_frame_pool_t){ .base = base, .taken = 0, .pages = pages };
    return true;
}

bool genesis_frame_pool_take(genesis_frame_pool_t *pool, uint64_t *out) {
    if (!pool || !out) return false;
    for (size_t i = 0; i < pool->pages; ++i) {
        const uint64_t bit = UINT64_C(1) << i;
        if (pool->taken & bit) continue;
        pool->taken |= bit;
        *out = pool->base + GENESIS_FRAME_SIZE * i;
        return true;
    }
    return false;
}

bool genesis_frame_pool_release(genesis_frame_pool_t *pool, uint64_t address) {
    if (!pool || address < pool->base || address % GENESIS_FRAME_SIZE) return false;
    const uint64_t index = (address - pool->base) / GENESIS_FRAME_SIZE;
    if (index >= pool->pages) return false;
    const uint64_t bit = UINT64_C(1) << index;
    if (!(pool->taken & bit)) return false;
    pool->taken &= ~bit;
    return true;
}
