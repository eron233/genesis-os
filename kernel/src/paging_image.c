#include "paging_image.h"
#define PAGE UINT64_C(4096)
static bool visit(const genesis_paging_pool_t *p,size_t root,size_t n,unsigned level,
    uint64_t prefix,uint32_t *seen) {
    if(n>=GENESIS_POOL_TABLES||p->level[n]!=level||p->owner[n]!=root+1||
        (*seen&(UINT32_C(1)<<n))) return false;
    *seen|=UINT32_C(1)<<n;
    for(size_t j=0;j<512;++j) {
        uint64_t e=p->entries[n][j];
        if(!e) continue;
        if(level==4&&j>=256) return false;
        const uint64_t va=prefix|((uint64_t)j<<(12+9*(level-1)));
        if(level==1) {
            uint64_t pa;unsigned permissions;
            if(va<0x10000||!genesis_x86_leaf_decode(p->bits,e,&pa,&permissions)||
                (pa>=p->base&&pa-p->base<GENESIS_PAGING_IMAGE_BYTES)) return false;
        } else {
            const uint64_t pa=e&~UINT64_C(0xfff);uint64_t expected;
            if(!genesis_x86_table_link(p->bits,pa,&expected)||e!=expected||pa<p->base) return false;
            const uint64_t slot=(pa-p->base)/PAGE;
            if(slot<GENESIS_POOL_ROOTS||slot>=GENESIS_POOL_TABLES||
                !visit(p,root,(size_t)slot,level-1,va,seen)) return false;
        }
    }
    return true;
}
bool genesis_paging_image_export(const genesis_paging_pool_t *p,size_t root,
    uint8_t *bytes,size_t length,uint64_t *root_address) {
    uint64_t dummy;uint32_t seen=0;
    if(!p||!bytes||!root_address||length!=GENESIS_PAGING_IMAGE_BYTES||root>=GENESIS_POOL_ROOTS||
        !genesis_x86_table_link(p->bits,p->base,&dummy)||
        p->base>UINT64_MAX-(GENESIS_POOL_TABLES-1u)*PAGE||
        !genesis_x86_table_link(p->bits,p->base+(GENESIS_POOL_TABLES-1u)*PAGE,&dummy)||
        !visit(p,root,root,4,0,&seen)) return false;
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n)
        if(p->owner[n]==root+1&&!(seen&(UINT32_C(1)<<n))) return false;
    /* Validate first; neither output is modified on failure. */
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n) for(size_t j=0;j<512;++j) {
        uint64_t e=(seen&(UINT32_C(1)<<n))?p->entries[n][j]:0;
        for(size_t b=0;b<8;++b) {bytes[n*4096+j*8+b]=(uint8_t)e;e>>=8;}
    }
    *root_address=p->base+root*PAGE;
    return true;
}
