#ifndef GENESIS_PAGING_CAPS_H
#define GENESIS_PAGING_CAPS_H
#include <stdbool.h>
#include <stdint.h>

typedef struct { uint32_t eax, ebx, ecx, edx; } genesis_cpuid_regs_t;
typedef bool (*genesis_cpuid_query_t)(void *ctx, uint32_t leaf, uint32_t subleaf, genesis_cpuid_regs_t *out);
typedef struct {
    bool msr, pae, long_mode, nx, la57;
    unsigned physical_bits, linear_bits;
} genesis_paging_caps_t;
/* Read advertised capabilities only. No privileged register accesses. */
bool genesis_paging_caps_probe(genesis_cpuid_query_t query, void *ctx, genesis_paging_caps_t *out);
bool genesis_paging_caps_native(genesis_paging_caps_t *out);
/* Conservative policy for the existing 4-level, 4 KiB, NX codec. */
bool genesis_paging_caps_compatible(const genesis_paging_caps_t *caps);
#endif
