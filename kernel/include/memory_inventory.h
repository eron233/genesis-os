#ifndef GENESIS_MEMORY_INVENTORY_H
#define GENESIS_MEMORY_INVENTORY_H
#include "memory_plan.h"
/* Host-side Multiboot1 map adapter. Caller supplies all additional reservations.
 * Does not dereference physical addresses or grant ownership of pages. */
bool genesis_memory_inventory(genesis_memory_plan_t *out,
    const uint8_t *map, size_t bytes, genesis_plan_range_t window,
    const genesis_plan_range_t *occupied, size_t occupied_count);
#endif
