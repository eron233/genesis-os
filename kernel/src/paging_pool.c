#include "paging_pool.h"
#define NONE GENESIS_POOL_TABLES
#define PAGE UINT64_C(4096)
static bool ready(const genesis_paging_pool_t *t) {
    return t && t->base && t->bits>=32 && t->bits<=52;
}
static bool active(const genesis_paging_pool_t *t,size_t root) {
    return ready(t)&&root<GENESIS_POOL_ROOTS&&t->level[root]==4&&t->owner[root]==root+1;
}
static void clear(genesis_paging_pool_t *t,size_t n,uint8_t level,uint8_t owner) {
    for(size_t i=0;i<512;++i) t->entries[n][i]=0;
    t->level[n]=level;t->owner[n]=owner;
}
static bool empty(const genesis_paging_pool_t *t,size_t n) {
    for(size_t i=0;i<512;++i) if(t->entries[n][i]) return false;
    return true;
}
static size_t child(const genesis_paging_pool_t *t,size_t root,uint64_t entry,unsigned level) {
    const uint64_t pa=entry&~UINT64_C(0xfff);uint64_t expected;
    if(!genesis_x86_table_link(t->bits,pa,&expected)||entry!=expected||pa<t->base) return NONE;
    const uint64_t n=(pa-t->base)/PAGE;
    return n>=GENESIS_POOL_ROOTS&&n<GENESIS_POOL_TABLES&&t->level[n]==level&&t->owner[n]==root+1?(size_t)n:NONE;
}
static bool indices(uint64_t va,uint16_t out[4]) {
    genesis_x86_indices_t x;
    if(!genesis_x86_user_indices(va,&x)) return false;
    out[0]=x.pml4;out[1]=x.pdpt;out[2]=x.pd;out[3]=x.pt;return true;
}
bool genesis_paging_pool_init(genesis_paging_pool_t *t,unsigned bits,uint64_t base) {
    uint64_t dummy;
    if(!t||!genesis_x86_table_link(bits,base,&dummy)||base>UINT64_MAX-(GENESIS_POOL_TABLES-1u)*PAGE||
        !genesis_x86_table_link(bits,base+(GENESIS_POOL_TABLES-1u)*PAGE,&dummy)) return false;
    t->base=base;t->bits=bits;
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n) clear(t,n,0,0);
    return true;
}
bool genesis_paging_pool_open(genesis_paging_pool_t *t,size_t root) {
    if(!ready(t)||root>=GENESIS_POOL_ROOTS||t->level[root]) return false;
    clear(t,root,4,(uint8_t)(root+1));return true;
}
bool genesis_paging_pool_close(genesis_paging_pool_t *t,size_t root) {
    if(!active(t,root)||!empty(t,root)) return false;
    for(size_t n=GENESIS_POOL_ROOTS;n<GENESIS_POOL_TABLES;++n) if(t->owner[n]==root+1) return false;
    clear(t,root,0,0);return true;
}
bool genesis_paging_pool_map(genesis_paging_pool_t *t,size_t root,uint64_t va,uint64_t pa,unsigned permissions) {
    uint16_t ix[4];uint64_t leaf;
    if(!active(t,root)||va%PAGE||!indices(va,ix)||!genesis_x86_leaf_encode(t->bits,pa,permissions,&leaf)||
        (pa>=t->base&&pa-t->base<GENESIS_POOL_TABLES*PAGE)) return false;
    for(size_t n=GENESIS_POOL_ROOTS;n<GENESIS_POOL_TABLES;++n) if(t->level[n]==1)
        for(size_t j=0;j<512;++j) {
            uint64_t old;unsigned p;
            if(genesis_x86_leaf_decode(t->bits,t->entries[n][j],&old,&p)&&old==pa) return false;
        }
    size_t n=root,depth=0;
    for(;depth<3;++depth) {
        const uint64_t entry=t->entries[n][ix[depth]];
        if(!entry) break;
        n=child(t,root,entry,3u-(unsigned)depth);
        if(n==NONE) return false;
    }
    if(depth==3&&t->entries[n][ix[3]]) return false;
    size_t slots[3],count=0;
    for(size_t j=GENESIS_POOL_ROOTS;j<GENESIS_POOL_TABLES&&count<3-depth;++j)
        if(!t->level[j]&&!t->owner[j]) slots[count++]=j;
    if(count<3-depth) return false;
    for(size_t j=0;j<count;++j,++depth) {
        const size_t next=slots[j];
        clear(t,next,(uint8_t)(3-depth),(uint8_t)(root+1));
        t->entries[n][ix[depth]]=(t->base+next*PAGE)|UINT64_C(7);n=next;
    }
    t->entries[n][ix[3]]=leaf;return true;
}
static bool walk(const genesis_paging_pool_t *t,size_t root,uint64_t va,uint16_t ix[4],size_t path[4]) {
    if(!active(t,root)||!indices(va,ix)) return false;
    path[0]=root;
    for(size_t d=0;d<3;++d) {
        path[d+1]=child(t,root,t->entries[path[d]][ix[d]],3u-(unsigned)d);
        if(path[d+1]==NONE) return false;
    }
    return true;
}
bool genesis_paging_pool_translate(const genesis_paging_pool_t *t,size_t root,uint64_t va,uint64_t *pa,unsigned *permissions) {
    uint16_t ix[4];size_t path[4];uint64_t address;unsigned p;
    if(!pa||!permissions||!walk(t,root,va,ix,path)||
        !genesis_x86_leaf_decode(t->bits,t->entries[path[3]][ix[3]],&address,&p)) return false;
    *pa=address+va%PAGE;*permissions=p;return true;
}
bool genesis_paging_pool_unmap(genesis_paging_pool_t *t,size_t root,uint64_t va) {
    uint16_t ix[4];size_t path[4];uint64_t pa;unsigned p;
    if(va%PAGE||!walk(t,root,va,ix,path)||!genesis_x86_leaf_decode(t->bits,t->entries[path[3]][ix[3]],&pa,&p)) return false;
    t->entries[path[3]][ix[3]]=0;
    for(size_t d=3;d>0;--d) {
        if(!empty(t,path[d])) break;
        t->entries[path[d-1]][ix[d-1]]=0;clear(t,path[d],0,0);
    }
    return true;
}
size_t genesis_paging_pool_used(const genesis_paging_pool_t *t) {
    if(!ready(t)) return 0;
    size_t count=0;
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n) if(t->level[n]) ++count;
    return count;
}
