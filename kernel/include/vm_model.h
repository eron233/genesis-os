#ifndef GENESIS_VM_MODEL_H
#define GENESIS_VM_MODEL_H
#include "page_arena.h"
#define GENESIS_VM_SPACES 8u
#define GENESIS_VM_MAPS 128u
#define GENESIS_VM_READ 1u
#define GENESIS_VM_WRITE 2u
#define GENESIS_VM_EXEC 4u
/* Host-only model. Trusted caller serializes all operations, supplies unique
 * epochs, and never accesses backing storage or embedded arena directly. */
typedef struct { uint64_t epoch, id; } genesis_vm_space_t;
typedef struct { uint64_t space, address; unsigned permissions; genesis_page_lease_t lease; } genesis_vm_mapping_t;
typedef struct {
    genesis_page_arena_t arena;
    uint64_t epoch, next_id, spaces[GENESIS_VM_SPACES];
    genesis_vm_mapping_t mappings[GENESIS_VM_MAPS];
} genesis_vm_t;
bool genesis_vm_init(genesis_vm_t *v, const genesis_memory_plan_t *plan, uint64_t epoch, uint8_t *bytes, size_t length);
bool genesis_vm_create(genesis_vm_t *v, genesis_vm_space_t *out);
bool genesis_vm_destroy(genesis_vm_t *v, genesis_vm_space_t space);
bool genesis_vm_map(genesis_vm_t *v, genesis_vm_space_t space, uint64_t address, unsigned permissions, const uint8_t *initial, size_t count);
bool genesis_vm_unmap(genesis_vm_t *v, genesis_vm_space_t space, uint64_t address);
bool genesis_vm_check(const genesis_vm_t *v, genesis_vm_space_t space, uint64_t address, unsigned access);
bool genesis_vm_read(const genesis_vm_t *v, genesis_vm_space_t space, uint64_t address, uint8_t *out, size_t count);
bool genesis_vm_write(genesis_vm_t *v, genesis_vm_space_t space, uint64_t address, const uint8_t *in, size_t count);
#endif
