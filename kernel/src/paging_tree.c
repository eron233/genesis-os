#include "paging_tree.h"
#define NONE GENESIS_TABLE_LIMIT
#define PAGE UINT64_C(4096)
static bool ready(const genesis_paging_tree_t *t) {
    return t && t->level[0]==4 && t->bits>=32 && t->bits<=52;
}
static void clear_table(genesis_paging_tree_t *t, size_t n, uint8_t level) {
    for (size_t i=0;i<512;++i) t->entries[n][i]=0;
    t->level[n]=level;
}
static size_t child(const genesis_paging_tree_t *t, uint64_t entry, unsigned level) {
    const uint64_t pa=entry&~UINT64_C(0xfff);
    uint64_t expected;
    if (!genesis_x86_table_link(t->bits,pa,&expected) || entry!=expected || pa<t->base) return NONE;
    const uint64_t n=(pa-t->base)/PAGE;
    return n<GENESIS_TABLE_LIMIT && t->level[n]==level ? (size_t)n : NONE;
}
static bool indices(uint64_t va, uint16_t out[4]) {
    genesis_x86_indices_t x;
    if (!genesis_x86_user_indices(va,&x)) return false;
    out[0]=x.pml4;out[1]=x.pdpt;out[2]=x.pd;out[3]=x.pt;
    return true;
}
bool genesis_paging_tree_init(genesis_paging_tree_t *t, unsigned bits, uint64_t base) {
    uint64_t dummy;
    if (!t || !genesis_x86_table_link(bits,base,&dummy) ||
        base>UINT64_MAX-(GENESIS_TABLE_LIMIT-1u)*PAGE ||
        !genesis_x86_table_link(bits,base+(GENESIS_TABLE_LIMIT-1u)*PAGE,&dummy)) return false;
    t->base=base;t->bits=bits;
    for(size_t n=0;n<GENESIS_TABLE_LIMIT;++n) clear_table(t,n,n==0?4:0);
    return true;
}
bool genesis_paging_tree_map(genesis_paging_tree_t *t,uint64_t va,uint64_t pa,unsigned permissions) {
    uint16_t ix[4]; uint64_t leaf;
    if (!ready(t) || va%PAGE || !indices(va,ix) || !genesis_x86_leaf_encode(t->bits,pa,permissions,&leaf) ||
        (pa>=t->base && pa-t->base<GENESIS_TABLE_LIMIT*PAGE)) return false;
    /* No physical aliases within this tree. */
    for(size_t n=0;n<GENESIS_TABLE_LIMIT;++n) if(t->level[n]==1)
        for(size_t j=0;j<512;++j) {
            uint64_t old;unsigned p;
            if (genesis_x86_leaf_decode(t->bits,t->entries[n][j],&old,&p) && old==pa) return false;
        }
    size_t n=0, depth=0;
    for(;depth<3;++depth) {
        const uint64_t entry=t->entries[n][ix[depth]];
        if(!entry) break;
        n=child(t,entry,3u-(unsigned)depth);
        if(n==NONE) return false;
    }
    if(depth==3 && t->entries[n][ix[3]]) return false;
    size_t free_slots[3], count=0;
    for(size_t j=1;j<GENESIS_TABLE_LIMIT && count<3-depth;++j)
        if(!t->level[j]) free_slots[count++]=j;
    if(count<3-depth) return false;
    /* Preflight completed; no fallible operation follows for a valid tree. */
    for(size_t j=0;j<count;++j,++depth) {
        const size_t next=free_slots[j];
        clear_table(t,next,(uint8_t)(3-depth));
        t->entries[n][ix[depth]]=(t->base+next*PAGE)|UINT64_C(7);
        n=next;
    }
    t->entries[n][ix[3]]=leaf;
    return true;
}
static bool walk(const genesis_paging_tree_t *t,uint64_t va,uint16_t ix[4],size_t path[4]) {
    if(!ready(t)||!indices(va,ix)) return false;
    path[0]=0;
    for(size_t d=0;d<3;++d) {
        path[d+1]=child(t,t->entries[path[d]][ix[d]],3u-(unsigned)d);
        if(path[d+1]==NONE) return false;
    }
    return true;
}
bool genesis_paging_tree_translate(const genesis_paging_tree_t *t,uint64_t va,uint64_t *pa,unsigned *permissions) {
    uint16_t ix[4];size_t path[4];uint64_t address;unsigned p;
    if(!pa||!permissions||!walk(t,va,ix,path)||
        !genesis_x86_leaf_decode(t->bits,t->entries[path[3]][ix[3]],&address,&p)) return false;
    *pa=address+(va%PAGE);*permissions=p;return true;
}
bool genesis_paging_tree_unmap(genesis_paging_tree_t *t,uint64_t va) {
    uint16_t ix[4];size_t path[4];uint64_t pa;unsigned p;
    if(va%PAGE||!walk(t,va,ix,path)||!genesis_x86_leaf_decode(t->bits,t->entries[path[3]][ix[3]],&pa,&p)) return false;
    t->entries[path[3]][ix[3]]=0;
    for(size_t d=3;d>0;--d) {
        bool empty=true;
        for(size_t j=0;j<512;++j) if(t->entries[path[d]][j]) {empty=false;break;}
        if(!empty) break;
        t->entries[path[d-1]][ix[d-1]]=0;
        clear_table(t,path[d],0);
    }
    return true;
}
size_t genesis_paging_tree_tables(const genesis_paging_tree_t *t) {
    if(!ready(t)) return 0;
    size_t count=0;
    for(size_t i=0;i<GENESIS_TABLE_LIMIT;++i) if(t->level[i]) ++count;
    return count;
}
