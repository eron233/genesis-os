#include "boot_memory.h"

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
