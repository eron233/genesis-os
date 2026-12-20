#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paging_pool.h"
#include "paging_tree.h"
static genesis_paging_pool_t pool,before;
int main(void) {
    const uint64_t va=0x10000;
    uint64_t pa=0;unsigned p=0;
    assert(!genesis_paging_pool_init(&pool,32,0xffff0000));
    assert(genesis_paging_pool_init(&pool,48,0x100000));
    assert(genesis_paging_pool_used(&pool)==0);
    assert(!genesis_paging_pool_map(&pool,0,va,0x200000,3));
    assert(genesis_paging_pool_open(&pool,0)&&genesis_paging_pool_open(&pool,1));
    assert(!genesis_paging_pool_open(&pool,0)&&!genesis_paging_pool_open(&pool,4));
    for(size_t i=0;i<9;++i) assert(genesis_paging_pool_map(&pool,0,((uint64_t)i<<39)+va,0x200000+i*4096,3));
    assert(genesis_paging_pool_used(&pool)==29);
    before=pool;
    assert(!genesis_paging_pool_map(&pool,1,va,0x300000,1));
    assert(!genesis_paging_pool_map(&pool,1,va,0x200000,1));
    assert(!genesis_paging_pool_close(&pool,0));
    assert(!memcmp(&pool,&before,sizeof(pool)));
    assert(genesis_paging_pool_unmap(&pool,0,va));
    assert(genesis_paging_pool_map(&pool,1,va,0x300000,5));
    assert(genesis_paging_pool_translate(&pool,1,va+4095,&pa,&p)&&pa==0x300fff&&p==5);
    assert(!genesis_paging_pool_translate(&pool,0,va,&pa,&p));
    assert(!genesis_paging_pool_map(&pool,0,va,0x300000,3));
    assert(!genesis_paging_pool_map(&pool,1,va+4096,0x100000,1));
    assert(!genesis_paging_pool_map(&pool,1,va+4096,0x301000,7));
    for(size_t i=1;i<9;++i) assert(genesis_paging_pool_unmap(&pool,0,((uint64_t)i<<39)+va));
    assert(genesis_paging_pool_close(&pool,0));
    assert(genesis_paging_pool_used(&pool)==4);
    assert(genesis_paging_pool_open(&pool,0));
    assert(!genesis_paging_pool_translate(&pool,0,va,&pa,&p));
    assert(genesis_paging_pool_close(&pool,0));
    assert(genesis_paging_pool_unmap(&pool,1,va)&&genesis_paging_pool_close(&pool,1));
    assert(genesis_paging_pool_used(&pool)==0);
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n) {
        assert(!pool.level[n]&&!pool.owner[n]);
        for(size_t i=0;i<512;++i) assert(!pool.entries[n][i]);
    }
    printf("Paging pool: shared capacity OK; table storage %zu -> %zu bytes\n",4*sizeof(genesis_paging_tree_t),sizeof(pool));
}
