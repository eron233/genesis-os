#include <cpuid.h>
#include "paging_caps.h"
#define BIT(n) (UINT32_C(1)<<(n))

bool genesis_paging_caps_probe(genesis_cpuid_query_t query, void *ctx, genesis_paging_caps_t *out) {
    genesis_cpuid_regs_t r;
    genesis_paging_caps_t caps={0};
    if (!query || !out || !query(ctx,0,0,&r) || r.eax<1) return false;
    const uint32_t basic=r.eax;
    if (!query(ctx,1,0,&r)) return false;
    caps.msr=(r.edx&BIT(5))!=0;
    caps.pae=(r.edx&BIT(6))!=0;
    if (basic>=7) {
        if (!query(ctx,7,0,&r)) return false;
        caps.la57=(r.ecx&BIT(16))!=0;
    }
    if (!query(ctx,UINT32_C(0x80000000),0,&r)) return false;
    const uint32_t extended=r.eax;
    if (extended>=UINT32_C(0x80000001)) {
        if (!query(ctx,UINT32_C(0x80000001),0,&r)) return false;
        caps.nx=(r.edx&BIT(20))!=0;
        caps.long_mode=(r.edx&BIT(29))!=0;
    }
    if (extended>=UINT32_C(0x80000008)) {
        if (!query(ctx,UINT32_C(0x80000008),0,&r)) return false;
        caps.physical_bits=r.eax&255u;
        caps.linear_bits=(r.eax>>8)&255u;
    }
    *out=caps;return true;
}
static bool native_query(void *ctx,uint32_t leaf,uint32_t subleaf,genesis_cpuid_regs_t *out) {
    (void)ctx;
    __cpuid_count(leaf,subleaf,out->eax,out->ebx,out->ecx,out->edx);
    return true;
}
bool genesis_paging_caps_native(genesis_paging_caps_t *out) {
    return genesis_paging_caps_probe(native_query,0,out);
}
bool genesis_paging_caps_compatible(const genesis_paging_caps_t *c) {
    return c && c->msr && c->pae && c->long_mode && c->nx &&
        c->physical_bits>=32 && c->physical_bits<=52 &&
        (c->linear_bits==48 || (c->linear_bits==57 && c->la57));
}
