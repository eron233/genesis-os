#ifndef GENESIS_SCHEDULER_SNAPSHOT_H
#define GENESIS_SCHEDULER_SNAPSHOT_H
#include "scheduler.h"
#define GENESIS_SNAPSHOT_HEADER 16u
#define GENESIS_SNAPSHOT_MAX (GENESIS_SNAPSHOT_HEADER + 8u * GENESIS_MAX_TASKS)
/* Diagnostic only. Caller owns a stable scheduler and disjoint output buffer.
 * Returns encoded length, or zero without writing on invalid input. */
size_t genesis_scheduler_snapshot(const genesis_scheduler_t *s, uint64_t sequence,
                                  uint8_t *out, size_t capacity);
#endif
