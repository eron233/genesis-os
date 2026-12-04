#include <cpuid.h>
#include <stddef.h>
#include "cpu_x86.h"

genesis_cpu_signature_t genesis_cpu_signature(uint32_t signature) {
    const uint32_t family = (signature >> 8u) & 0x0Fu;
    const uint32_t model = (signature >> 4u) & 0x0Fu;
    return (genesis_cpu_signature_t){
        .family = family + (family == 0x0Fu ? (signature >> 20u) & 0xFFu : 0u),
        .model = model | ((family == 6u || family == 0x0Fu) ? (signature >> 12u) & 0xF0u : 0u),
        .stepping = signature & 0x0Fu,
    };
}

bool genesis_cpu_read(char out[13], genesis_cpu_signature_t *signature) {
    if (!out || !signature) return false;
    unsigned int a, b, c, d;
    __cpuid(0u, a, b, c, d);
    if (a < 1u) return false;
    const unsigned int vendor[] = {b, d, c};
    for (size_t i = 0; i < 12u; ++i)
        out[i] = (char)((vendor[i / 4u] >> ((i % 4u) * 8u)) & 0xFFu);
    out[12] = '\0';
    __cpuid(1u, a, b, c, d);
    *signature = genesis_cpu_signature(a);
    return true;
}
