#ifndef GENESIS_MEMORY_PLAN_H
#define GENESIS_MEMORY_PLAN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define GENESIS_PLAN_PAGE UINT64_C(4096)
#define GENESIS_PLAN_MAX_PAGES 16384u
#define GENESIS_PLAN_MAX_RANGES 128u
/* All ranges are half-open. The caller must supply ALL occupied regions. */
typedef struct { uint64_t begin, end; } genesis_plan_range_t;
typedef struct {
    uint64_t base;
    size_t pages, available;
    uint64_t bitmap[GENESIS_PLAN_MAX_PAGES / 64u];
} genesis_memory_plan_t;
/* Metadata only: no physical memory access, allocation or ownership transfer. */
bool genesis_memory_plan_build(genesis_memory_plan_t *out, genesis_plan_range_t window,
    const genesis_plan_range_t *usable, size_t usable_count,
    const genesis_plan_range_t *reserved, size_t reserved_count);
bool genesis_memory_plan_contains(const genesis_memory_plan_t *plan, uint64_t address);
#endif
