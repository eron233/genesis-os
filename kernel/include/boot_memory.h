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
/* Ranges are half-open: [begin, end). The caller must supply all occupied ranges. */
typedef struct {
    uint64_t begin;
    uint64_t end;
} genesis_memory_range_t;

typedef struct {
    uint32_t flags;
    genesis_memory_range_t info_prefix;
    genesis_memory_range_t map;
} genesis_boot_metadata_t;

/* Only the prefix we read and its map, not a complete reservation inventory. */
bool genesis_boot_read_metadata(const uint8_t *prefix, size_t bytes, uint32_t info,
                                genesis_boot_metadata_t *out);
bool genesis_boot_memory_from_multiboot(uint32_t info, genesis_boot_memory_t *out,
                                        genesis_boot_metadata_t *metadata);
bool genesis_boot_find_arena(const uint8_t *map, size_t bytes, genesis_memory_range_t window,
                             const genesis_memory_range_t *occupied, size_t occupied_count,
                             size_t pages, uint64_t *out);
#endif
