#include <assert.h>
#include <stdio.h>
#include "paging_codec.h"
static uint64_t state=UINT64_C(0x832fea3189);
static uint64_t next(void) { state^=state<<13;state^=state>>7;state^=state<<17;return state; }
int main(void) {
    const uint64_t nx=UINT64_C(1)<<63;
    uint64_t e=0,pa=0;unsigned p=0;
    assert(genesis_x86_leaf_encode(48,0x12345000,GENESIS_X86_READ,&e) && e==(nx|0x12345005));
    assert(genesis_x86_leaf_encode(48,0x12345000,GENESIS_X86_READ|GENESIS_X86_WRITE,&e) && e==(nx|0x12345007));
    assert(genesis_x86_leaf_encode(48,0x12345000,GENESIS_X86_READ|GENESIS_X86_EXEC,&e) && e==0x12345005);
    assert(genesis_x86_table_link(48,0x12345000,&e) && e==0x12345007);
    for(unsigned bits=32;bits<=52;++bits) {
        const uint64_t max=(UINT64_C(1)<<bits)-4096;
        for(unsigned perms=0;perms<16;++perms) {
            e=123;
            const bool valid=perms==1||perms==3||perms==5;
            assert(genesis_x86_leaf_encode(bits,max,perms,&e)==valid);
            if(valid) {assert(genesis_x86_leaf_decode(bits,e|0x60,&pa,&p));assert(pa==max&&p==perms);}
            else assert(e==123);
        }
        assert(!genesis_x86_table_link(bits,max+4096,&e));
        assert(!genesis_x86_table_link(bits,max+1,&e));
        assert(!genesis_x86_leaf_encode(bits,0,1,&e));
        assert(genesis_x86_leaf_encode(bits,max,1,&e));
        assert(!genesis_x86_leaf_decode(bits,e|(UINT64_C(1)<<bits),&pa,&p));
        assert(!genesis_x86_leaf_decode(bits,e|128,&pa,&p));
        assert(!genesis_x86_leaf_decode(bits,e&~1uLL,&pa,&p));
        assert(!genesis_x86_leaf_decode(bits,e&~4uLL,&pa,&p));
    }
    assert(!genesis_x86_leaf_encode(31,4096,1,&e));
    assert(!genesis_x86_leaf_encode(53,4096,1,&e));
    assert(!genesis_x86_leaf_decode(48,0x1007,&pa,&p));
    genesis_x86_indices_t i;
    assert(!genesis_x86_user_indices(0xffff800000000000ULL,&i));
    assert(!genesis_x86_user_indices(0xffff,&i));
    assert(!genesis_x86_user_indices(UINT64_C(1)<<47,&i));
    assert(genesis_x86_user_indices((UINT64_C(1)<<47)-1,&i));
    assert(i.pml4==255&&i.pdpt==511&&i.pd==511&&i.pt==511&&i.offset==4095);
    for(unsigned n=0;n<10000;++n) {
        uint64_t va=(next()&((UINT64_C(1)<<47)-1))|0x10000;
        assert(genesis_x86_user_indices(va,&i));
        assert((((uint64_t)i.pml4<<39)|((uint64_t)i.pdpt<<30)|((uint64_t)i.pd<<21)|((uint64_t)i.pt<<12)|i.offset)==va);
        unsigned bits=32+next()%21, perms=(unsigned[]){1,3,5}[next()%3];
        uint64_t addr=(next()&(((UINT64_C(1)<<bits)-1)&~UINT64_C(0xfff)))|4096;
        assert(genesis_x86_leaf_encode(bits,addr,perms,&e));
        assert(genesis_x86_leaf_decode(bits,e,&pa,&p)&&pa==addr&&p==perms);
    }
    puts("Paging codec: 10000 round trips OK");
}
