#ifndef GENESIS_PAGED_SNAPSHOT_H
#define GENESIS_PAGED_SNAPSHOT_H
#include "paged_spaces.h"
#include "paging_image.h"
/* Diagnostic snapshot selected by live space identity, not a raw root slot.
 * Serialized caller, disjoint buffers. Snapshot becomes stale after mutation;
 * it grants no ownership of frames and must never be installed in CR3. */
bool genesis_paged_snapshot(const genesis_paged_spaces_t *s,genesis_paged_id_t id,
    uint8_t *bytes,size_t length,uint64_t *root_address);
#endif
