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
#endif
