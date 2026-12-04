#ifndef GENESIS_BOOT_MEMORY_H
#define GENESIS_BOOT_MEMORY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t entries;
    uint64_t usable_bytes;
} genesis_boot_memory_t;

bool genesis_boot_memory_scan(const uint8_t *map, size_t bytes, genesis_boot_memory_t *out);
bool genesis_boot_memory_from_multiboot(uint32_t info, genesis_boot_memory_t *out);
/* Ranges are half-open: [begin, end). The caller must supply all occupied ranges. */
typedef struct {
    uint64_t begin;
    uint64_t end;
} genesis_memory_range_t;

bool genesis_boot_find_arena(const uint8_t *map, size_t bytes, genesis_memory_range_t window,
                             const genesis_memory_range_t *occupied, size_t occupied_count,
                             size_t pages, uint64_t *out);
#endif
