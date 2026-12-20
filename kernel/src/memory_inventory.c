#include "memory_inventory.h"

static uint64_t read_le(const uint8_t *p, size_t n) {
    uint64_t v = 0;
    for (size_t i = 0; i < n; ++i) v |= (uint64_t)p[i] << (8u * i);
    return v;
}

bool genesis_memory_inventory(genesis_memory_plan_t *out,
    const uint8_t *map, size_t bytes, genesis_plan_range_t window,
    const genesis_plan_range_t *occupied, size_t occupied_count) {
    if (!out || !map || !bytes || bytes > 8192u ||
        occupied_count >= GENESIS_PLAN_MAX_RANGES || (occupied_count && !occupied)) return false;
    /* Conservatively reserve legacy low memory, including VGA and firmware areas. */
    genesis_plan_range_t usable[GENESIS_PLAN_MAX_RANGES];
    genesis_plan_range_t reserved[GENESIS_PLAN_MAX_RANGES];
    size_t u = 0, r = 1, records = 0;
    reserved[0] = (genesis_plan_range_t){0, UINT64_C(0x100000)};
    for (size_t i = 0; i < occupied_count; ++i) {
        if (occupied[i].begin >= occupied[i].end) return false;
        reserved[r++] = occupied[i];
    }
    while (bytes) {
        if (bytes < 4u || ++records > GENESIS_PLAN_MAX_RANGES) return false;
        const uint64_t size = read_le(map, 4);
        if (size < 20u || size > bytes - 4u) return false;
        const uint64_t begin = read_le(map + 4, 8);
        const uint64_t length = read_le(map + 12, 8);
        const uint64_t type = read_le(map + 20, 4);
        if (length > UINT64_MAX - begin) return false;
        if (length) {
            const genesis_plan_range_t range = {begin, begin + length};
            if (type == 1u) {
                if (u == GENESIS_PLAN_MAX_RANGES) return false;
                usable[u++] = range;
            } else {
                if (r == GENESIS_PLAN_MAX_RANGES) return false;
                reserved[r++] = range;
            }
        }
        const size_t stride = (size_t)size + 4u;
        map += stride;
        bytes -= stride;
    }
    return genesis_memory_plan_build(out, window, usable, u, reserved, r);
}
