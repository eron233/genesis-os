#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "boot_memory.h"

static void put32(uint8_t *p, uint32_t value) {
    for (unsigned i = 0; i < 4u; ++i)
        p[i] = (uint8_t)(value >> (8u * i));
}
int main(void) {
    uint8_t bytes[52] = {0};
    genesis_boot_metadata_t out = {0};
    put32(bytes, (1u << 6) | (1u << 2));
    put32(bytes + 44, 24u);
    put32(bytes + 48, 0x10000u);
    assert(genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    assert(out.info_prefix.begin == 0x20000u && out.info_prefix.end == 0x20034u);
    assert(out.map.begin == 0x10000u && out.map.end == 0x10018u);
    assert(out.flags == ((1u << 6) | (1u << 2)));
    assert(!genesis_boot_read_metadata(NULL, sizeof(bytes), 0x20000u, &out));
    assert(!genesis_boot_read_metadata(bytes, 51u, 0x20000u, &out));
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0u, &out));
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), (1u << 30) - 51u, &out));
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, NULL));
    put32(bytes + 48, (1u << 30) - 23u);
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    put32(bytes + 48, 0x20033u);
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    put32(bytes + 48, 0x20034u);
    assert(genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    put32(bytes + 44, 0u);
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    put32(bytes + 44, (1u << 20) + 1u);
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
    put32(bytes + 44, 24u);
    memset(bytes, 0, 4);
    assert(!genesis_boot_read_metadata(bytes, sizeof(bytes), 0x20000u, &out));
}
