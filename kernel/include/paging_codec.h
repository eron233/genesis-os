#ifndef GENESIS_PAGING_CODEC_H
#define GENESIS_PAGING_CODEC_H
#include <stdbool.h>
#include <stdint.h>
#define GENESIS_X86_READ 1u
#define GENESIS_X86_WRITE 2u
#define GENESIS_X86_EXEC 4u
/* Offline codec for four-level x86-64 paging, 4 KiB pages, user mappings.
 * Assumes ordinary RAM, NXE enabled, no memory encryption or protection keys.
 * Does not allocate tables, access memory, or change CPU registers. */
typedef struct { uint16_t pml4, pdpt, pd, pt, offset; } genesis_x86_indices_t;
bool genesis_x86_user_indices(uint64_t va, genesis_x86_indices_t *out);
bool genesis_x86_leaf_encode(unsigned physical_bits, uint64_t physical, unsigned permissions, uint64_t *out);
bool genesis_x86_leaf_decode(unsigned physical_bits, uint64_t entry, uint64_t *physical, unsigned *permissions);
bool genesis_x86_table_link(unsigned physical_bits, uint64_t physical, uint64_t *out);
#endif
