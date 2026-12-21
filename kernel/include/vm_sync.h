#ifndef GENESIS_VM_SYNC_H
#define GENESIS_VM_SYNC_H
#include <stdatomic.h>
#include "vm_model.h"
/* Host-only facade. Initialize before sharing; never bypass the gate,
 * reinitialize concurrently, or alias the VM/backing storage with I/O. */
typedef enum { GENESIS_VM_OK, GENESIS_VM_BUSY, GENESIS_VM_REJECTED } genesis_vm_result_t;
typedef struct { atomic_bool gate; genesis_vm_t model; } genesis_vm_sync_t;
typedef struct { size_t spaces, mappings, free_pages; } genesis_vm_stats_t;
bool genesis_vm_sync_init(genesis_vm_sync_t *s, const genesis_memory_plan_t *plan, uint64_t epoch, uint8_t *bytes, size_t length);
genesis_vm_result_t genesis_vm_sync_create(genesis_vm_sync_t *s, genesis_vm_space_t *out);
genesis_vm_result_t genesis_vm_sync_destroy(genesis_vm_sync_t *s, genesis_vm_space_t space);
genesis_vm_result_t genesis_vm_sync_map(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, unsigned permissions, const uint8_t *initial, size_t count);
genesis_vm_result_t genesis_vm_sync_unmap(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address);
genesis_vm_result_t genesis_vm_sync_check(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, unsigned access);
genesis_vm_result_t genesis_vm_sync_read(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, uint8_t *out, size_t count);
genesis_vm_result_t genesis_vm_sync_write(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, const uint8_t *in, size_t count);
genesis_vm_result_t genesis_vm_sync_stats(genesis_vm_sync_t *s, genesis_vm_stats_t *out);
#endif
