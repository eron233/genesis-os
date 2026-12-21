#include <assert.h>
#include <stdio.h>
#include "paging_caps.h"
#define BIT(n) (UINT32_C(1)<<(n))
typedef struct {uint32_t basic,ext,standard,features,width,extra,fail; unsigned calls;} fixture_t;
static bool mock(void *ctx,uint32_t leaf,uint32_t subleaf,genesis_cpuid_regs_t *out) {
    fixture_t *f=ctx;
    assert(subleaf==0);++f->calls;
    if(leaf==f->fail) return false;
    *out=(genesis_cpuid_regs_t){0};
    switch(leaf) {
    case 0:out->eax=f->basic;break;
    case 1:assert(f->basic>=1);out->edx=f->standard;break;
    case 7:assert(f->basic>=7);out->ecx=f->extra;break;
    case 0x80000000:out->eax=f->ext;break;
    case 0x80000001:assert(f->ext>=leaf);out->edx=f->features;break;
    case 0x80000008:assert(f->ext>=leaf);out->eax=f->width;break;
    default:assert(0);return false;
    }
    return true;
}
int main(void) {
    fixture_t f={7,0x80000008,BIT(5)|BIT(6),BIT(20)|BIT(29),48u<<8|52u,0,UINT32_MAX,0};
    genesis_paging_caps_t c;
    assert(genesis_paging_caps_probe(mock,&f,&c)&&f.calls==6&&genesis_paging_caps_compatible(&c));
    for(unsigned flags=0;flags<16;++flags) {
        f.standard=((flags&1)?BIT(5):0)|((flags&2)?BIT(6):0);
        f.features=((flags&4)?BIT(20):0)|((flags&8)?BIT(29):0);
        assert(genesis_paging_caps_probe(mock,&f,&c));
        assert(genesis_paging_caps_compatible(&c)==(flags==15));
    }
    for(unsigned pa=0;pa<256;++pa) for(unsigned va=0;va<256;++va) {
        f.width=va<<8|pa;f.extra=BIT(16);
        assert(genesis_paging_caps_probe(mock,&f,&c));
        assert(c.physical_bits==pa&&c.linear_bits==va);
        assert(genesis_paging_caps_compatible(&c)==(pa>=32&&pa<=52&&(va==48||va==57)));
    }
    f.width=57u<<8|48u;f.extra=0;
    assert(genesis_paging_caps_probe(mock,&f,&c)&&!genesis_paging_caps_compatible(&c));
    f.basic=1;f.ext=0x80000001;f.calls=0;
    assert(genesis_paging_caps_probe(mock,&f,&c)&&f.calls==4&&!c.la57&&!c.physical_bits&&!genesis_paging_caps_compatible(&c));
    f.ext=0x80000000;f.calls=0;
    assert(genesis_paging_caps_probe(mock,&f,&c)&&f.calls==3&&!c.nx&&!c.long_mode);
    f.fail=1;c.physical_bits=123;
    assert(!genesis_paging_caps_probe(mock,&f,&c)&&c.physical_bits==123);
    assert(!genesis_paging_caps_probe(0,&f,&c)&&!genesis_paging_caps_probe(mock,&f,0));
    assert(!genesis_paging_caps_compatible(0));
    assert(genesis_paging_caps_native(&c));
    printf("Native CPUID: physical=%u linear=%u NX=%d compatible=%d\n",c.physical_bits,c.linear_bits,c.nx,genesis_paging_caps_compatible(&c));
    puts("Paging caps: 65536 width pairs and 16 feature combinations OK");
}
