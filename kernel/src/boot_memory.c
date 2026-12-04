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

static bool overlaps(genesis_memory_range_t a, genesis_memory_range_t b) {
    return a.begin < a.end && b.begin < b.end && a.begin < b.end && b.begin < a.end;
}

enum { MB_PREFIX_BYTES = 52u, MB_MAX_MAP_BYTES = 1u << 20 };

bool genesis_boot_read_metadata(const uint8_t *prefix, size_t bytes, uint32_t info,
                                genesis_boot_metadata_t *out) {
    if (!prefix || bytes < MB_PREFIX_BYTES || !mapped(info, MB_PREFIX_BYTES) || !out)
        return false;
    const uint32_t flags = (uint32_t)load_le(prefix, 4u);
    const uint32_t length = (uint32_t)load_le(prefix + 44u, 4u);
    const uint32_t address = (uint32_t)load_le(prefix + 48u, 4u);
    if (!(flags & (1u << 6)) || !length || length > MB_MAX_MAP_BYTES || !mapped(address, length))
        return false;
    const genesis_boot_metadata_t checked = {
        .flags = flags,
        .info_prefix = {info, (uint64_t)info + MB_PREFIX_BYTES},
        .map = {address, (uint64_t)address + length},
    };
    if (overlaps(checked.info_prefix, checked.map))
        return false;
    *out = checked;
    return true;
}

bool genesis_boot_memory_from_multiboot(uint32_t info, genesis_boot_memory_t *out,
                                        genesis_boot_metadata_t *metadata) {
    if (!mapped(info, MB_PREFIX_BYTES) || !out || !metadata) return false;
    genesis_boot_metadata_t checked;
    if (!genesis_boot_read_metadata((const uint8_t *)(uintptr_t)info, MB_PREFIX_BYTES,
                                    info, &checked) ||
        !genesis_boot_memory_scan((const uint8_t *)(uintptr_t)checked.map.begin,
                                  (size_t)(checked.map.end - checked.map.begin), out))
        return false;
    *metadata = checked;
    return true;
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
