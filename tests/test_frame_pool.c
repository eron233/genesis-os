#include <assert.h>
#include <stdio.h>
#include "frame_pool.h"

int main(void) {
    genesis_frame_pool_t pool;
    uint64_t frame = 0;
    assert(!genesis_frame_pool_init(&pool, 0x1001u, 3u));
    assert(!genesis_frame_pool_init(&pool, 0x1000u, 0u));
    assert(!genesis_frame_pool_init(&pool, 0x1000u, GENESIS_FRAME_POOL_MAX + 1u));
    assert(!genesis_frame_pool_init(&pool, UINT64_MAX & ~UINT64_C(4095), 2u));
    assert(genesis_frame_pool_init(&pool, 0x1000u, 3u));
    assert(!genesis_frame_pool_release(&pool, 0x1000u));
    assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x1000u);
    assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x2000u);
    assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x3000u);
    assert(!genesis_frame_pool_take(&pool, &frame) && frame == 0x3000u);
    assert(!genesis_frame_pool_release(&pool, 0x4000u));
    assert(!genesis_frame_pool_release(&pool, 0x2001u));
    assert(genesis_frame_pool_release(&pool, 0x2000u));
    assert(!genesis_frame_pool_release(&pool, 0x2000u));
    assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x2000u);
    assert(genesis_frame_pool_init(&pool, 0x1000u, GENESIS_FRAME_POOL_MAX));
    for (size_t i = 0; i < GENESIS_FRAME_POOL_MAX; ++i)
        assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x1000u + i * GENESIS_FRAME_SIZE);
    assert(!genesis_frame_pool_take(&pool, &frame));
    assert(genesis_frame_pool_release(&pool, 0x40000u));
    assert(genesis_frame_pool_take(&pool, &frame) && frame == 0x40000u);
    puts("Frame pool: bounded arena OK");
}
