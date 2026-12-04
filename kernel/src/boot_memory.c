#include "boot_memory.h"
#include "frame_pool.h"

static uint64_t load_le(const uint8_t *p, size_t n) {
    uint64_t v = 0;
    for (size_t i = 0; i < n; ++i) v |= (uint64_t)p[i] << (i * 8u);
    return v;
}

bool genesis_boot_memory_scan(const uint8_t *map, size_t bytes, genesis_boot_memory_t *out) {
    if (!map || !bytes || !out) return false;
    genesis_boot_memory_t result = {0};
    while (bytes) {
        if (bytes < 4u) return false;
        const uint64_t size = load_le(map, 4u);
        if (size < 20u || size > bytes - 4u) return false;
        const uint64_t base = load_le(map + 4u, 8u);
        const uint64_t len = load_le(map + 12u, 8u);
        if (len > UINT64_MAX - base) return false;
        if (load_le(map + 20u, 4u) == 1u) {
            if (len > UINT64_MAX - result.usable_bytes) return false;
            result.usable_bytes += len;
        }
        ++result.entries;
        const size_t stride = (size_t)size + 4u;
        map += stride;
        bytes -= stride;
    }
    *out = result;
    return true;
}

static bool mapped(uint32_t address, uint32_t length) {
    /* O bootstrap inicial mapeia somente o primeiro GiB. */
    return address != 0u && (uint64_t)address + length <= (1ull << 30);
}

bool genesis_boot_memory_from_multiboot(uint32_t info, genesis_boot_memory_t *out) {
    if (!mapped(info, 52u) || !out) return false;
    const uint8_t *m = (const uint8_t *)(uintptr_t)info;
    if ((load_le(m, 4u) & (1u << 6)) == 0u) return false;
    const uint32_t length = (uint32_t)load_le(m + 44u, 4u);
    const uint32_t address = (uint32_t)load_le(m + 48u, 4u);
    if (!length || length > (1u << 20) || !mapped(address, length)) return false;
    return genesis_boot_memory_scan((const uint8_t *)(uintptr_t)address, length, out);
}

static bool overlaps(genesis_memory_range_t a, genesis_memory_range_t b) {
    return a.begin < a.end && b.begin < b.end && a.begin < b.end && b.begin < a.end;
}

bool genesis_boot_find_arena(const uint8_t *map, size_t bytes, genesis_memory_range_t window,
                             const genesis_memory_range_t *occupied, size_t occupied_count,
                             size_t pages, uint64_t *out) {
    const uint64_t max_window = UINT64_C(64) << 20;
    if (!out || !window.begin || window.begin >= window.end ||
        window.begin % GENESIS_FRAME_SIZE || window.end % GENESIS_FRAME_SIZE ||
        window.end - window.begin > max_window ||
        occupied_count > 64u || (occupied_count && !occupied) ||
        !pages || pages > GENESIS_FRAME_POOL_MAX || bytes > 128u * 64u) return false;

    genesis_boot_memory_t validated;
    if (!genesis_boot_memory_scan(map, bytes, &validated) || validated.entries > 128u) return false;
    for (size_t i = 0; i < occupied_count; ++i)
        if (occupied[i].begin >= occupied[i].end) return false;

    const uint64_t required = pages * GENESIS_FRAME_SIZE;
    for (uint64_t from = window.begin; required <= window.end - from; from += GENESIS_FRAME_SIZE) {
        const genesis_memory_range_t candidate = {from, from + required};
        bool rejected = false;
        for (size_t i = 0; i < occupied_count; ++i)
            if (overlaps(candidate, occupied[i])) {
                rejected = true;
                break;
            }
        if (rejected) continue;

        bool covered = false;
        for (size_t offset = 0; offset < bytes;) {
            const uint8_t *p = map + offset;
            const uint64_t start = load_le(p + 4u, 8u);
            const genesis_memory_range_t region = {start, start + load_le(p + 12u, 8u)};
            if (load_le(p + 20u, 4u) == 1u) {
                if (candidate.begin >= region.begin && candidate.end <= region.end)
                    covered = true;
            } else if (overlaps(candidate, region)) {
                rejected = true;
                break;
            }
            offset += (size_t)load_le(p, 4u) + 4u;
        }
        if (covered && !rejected) {
            *out = from;
            return true;
        }
    }
    return false;
}
