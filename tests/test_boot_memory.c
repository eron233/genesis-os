#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "boot_memory.h"

static void le(uint8_t *dst, uint64_t value, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        dst[i] = (uint8_t)value;
        value >>= 8u;
    }
}

static void entry(uint8_t *p, uint32_t size, uint64_t base, uint64_t len, uint32_t type) {
    le(p, size, 4u);
    le(p + 4u, base, 8u);
    le(p + 12u, len, 8u);
    le(p + 20u, type, 4u);
}

int main(void) {
    uint8_t data[52] = {0};
    genesis_boot_memory_t result = {0};
    entry(data, 24u, 0u, 0xA0000u, 1u);
    entry(data + 28u, 20u, 0xA0000u, 0x60000u, 2u);
    assert(genesis_boot_memory_scan(data, sizeof(data), &result));
    assert(result.entries == 2u && result.usable_bytes == 0xA0000u);
    assert(!genesis_boot_memory_scan(data, sizeof(data) - 1u, &result));
    assert(result.entries == 2u && result.usable_bytes == 0xA0000u);
    le(data, 19u, 4u);
    assert(!genesis_boot_memory_scan(data, sizeof(data), &result));
    entry(data, 24u, UINT64_MAX - 1u, 2u, 1u);
    assert(!genesis_boot_memory_scan(data, sizeof(data), &result));
    assert(!genesis_boot_memory_scan(NULL, sizeof(data), &result));
    assert(!genesis_boot_memory_scan(data, 0u, &result));
    assert(!genesis_boot_memory_scan(data, sizeof(data), NULL));
    puts("Boot memory: map parser OK");
}
