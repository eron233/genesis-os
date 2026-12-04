#ifndef GENESIS_CPU_X86_H
#define GENESIS_CPU_X86_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
} genesis_cpu_signature_t;

genesis_cpu_signature_t genesis_cpu_signature(uint32_t signature);
bool genesis_cpu_read(char out[13], genesis_cpu_signature_t *signature);
#endif
