#ifndef GENESIS_BOOT_RESERVATIONS_H
#define GENESIS_BOOT_RESERVATIONS_H
#include "memory_plan.h"
#define GENESIS_BOOT_RESERVATION_MAX 5u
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
/* Strict subset of Multiboot1: flags 0,1,2,6,9 only. Requires map (bit 6).
 * Reserves image, info, map and optional command/loader strings.
 * Does not prove firmware/device reservations complete or grant ownership. */
bool genesis_boot_reservations(genesis_boot_snapshot_t snapshot, uint32_t info,
    genesis_plan_range_t image, genesis_boot_reservations_t *out);
#endif
