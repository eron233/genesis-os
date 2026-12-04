#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "boot_memory.h"
#include "frame_pool.h"

static void le(uint8_t *dst, uint64_t value, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        dst[i] = (uint8_t)value;
        value >>= 8u;
    }
}
static void entry(uint8_t *p, uint64_t base, uint64_t len, uint32_t type) {
    le(p, 20u, 4u);
    le(p + 4u, base, 8u);
    le(p + 12u, len, 8u);
    le(p + 20u, type, 4u);
}

int main(void) {
    uint8_t map[72] = {0};
    uint64_t arena = 0;
    const genesis_memory_range_t window = {0x1000u, 0xB000u};
    genesis_memory_range_t busy[] = {{0x3001u, 0x3002u}, {0x7000u, 0x8000u}};
    entry(map, 0x1000u, 0x6000u, 1u);
    entry(map + 24u, 0x5001u, 0x0001u, 2u);
    entry(map + 48u, 0x7000u, 0x4000u, 1u);
    assert(genesis_boot_find_arena(map, sizeof(map), window, busy, 2u, 2u, &arena));
    assert(arena == 0x1000u);
    busy[0] = (genesis_memory_range_t){0x1000u, 0x3001u};
    assert(genesis_boot_find_arena(map, sizeof(map), window, busy, 2u, 2u, &arena));
    assert(arena == 0x8000u);
    assert(!genesis_boot_find_arena(map, sizeof(map) - 1u, window, busy, 2u, 2u, &arena));
    assert(!genesis_boot_find_arena(map, sizeof(map), window, busy, 2u, 4u, &arena));
    assert(!genesis_boot_find_arena(map, sizeof(map), window, NULL, 2u, 2u, &arena));
    assert(!genesis_boot_find_arena(map, sizeof(map), (genesis_memory_range_t){0x1000u, UINT64_MAX}, busy, 2u, 2u, &arena));
    assert(arena == 0x8000u);
    genesis_frame_pool_t pool;
    assert(genesis_frame_pool_init(&pool, arena, 2u));
    assert(genesis_frame_pool_take(&pool, &arena) && arena == 0x8000u);
    assert(genesis_frame_pool_take(&pool, &arena) && arena == 0x9000u);
    assert(!genesis_frame_pool_take(&pool, &arena));
    puts("Boot arena: reserved ranges excluded");
}
