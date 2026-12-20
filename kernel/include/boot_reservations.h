#ifndef GENESIS_BOOT_RESERVATIONS_H
#define GENESIS_BOOT_RESERVATIONS_H
#include "memory_plan.h"
#define GENESIS_BOOT_MODULE_MAX 16u
#define GENESIS_BOOT_RESERVATION_MAX (8u + 2u * GENESIS_BOOT_MODULE_MAX)
#define GENESIS_BOOT_STRING_MAX 4096u
/* Synthetic contiguous snapshot, not a physical pointer. */
typedef struct {
    const uint8_t *bytes;
    size_t length;
    uint64_t base;
} genesis_boot_snapshot_t;
typedef struct {
    size_t count;
    genesis_plan_range_t ranges[GENESIS_BOOT_RESERVATION_MAX];
} genesis_boot_reservations_t;
/* Strict subset of Multiboot1: flags 0,1,2,3,6,9,12. Requires map (bit 6).
 * Reserves image, info, map, optional strings and module descriptors/payloads and framebuffer/palette.
 * Does not prove firmware/device reservations complete or grant ownership. */
bool genesis_boot_reservations(genesis_boot_snapshot_t snapshot, uint32_t info,
    genesis_plan_range_t image, genesis_boot_reservations_t *out);
/* Compose only the map referenced by the validated snapshot. Additional ranges
 * must include all other occupied memory. No physical memory access. */
bool genesis_boot_memory_plan(genesis_boot_snapshot_t snapshot, uint32_t info,
    genesis_plan_range_t image, genesis_plan_range_t window,
    const genesis_plan_range_t *extra, size_t extra_count, genesis_memory_plan_t *out);
#endif
