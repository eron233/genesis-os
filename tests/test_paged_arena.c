#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paged_arena.h"
static genesis_paged_arena_t space;
static uint8_t bytes[48*4096+2];
int main(void) {
    genesis_memory_plan_t plan={.base=0x100000,.pages=48,.available=15,.bitmap={UINT64_C(0xfffe00000000)}};
    const uint64_t va=0x10000;
    uint8_t in=91,out=0;
    memset(bytes,0xa5,sizeof(bytes));
    /* Shift by two pages so a data frame overlaps the table reservation. */
    assert(!genesis_paged_arena_init(&space,&plan,48,plan.base+8192,1,1,bytes+1,sizeof(bytes)-2));
    assert(!genesis_paged_arena_init(&space,&plan,48,plan.base,0,1,bytes+1,sizeof(bytes)-2));
    assert(genesis_paged_arena_init(&space,&plan,48,plan.base,1,2,bytes+1,sizeof(bytes)-2));
    assert(genesis_paged_arena_map(&space,va,3,&in,1));
    assert(genesis_paged_arena_read(&space,va,&out,1)&&out==in);
    assert(genesis_paged_arena_map(&space,va+4096,5,&in,1));
    assert(!genesis_paged_arena_write(&space,va+4096,&in,1));
    assert(!genesis_paged_arena_read(&space,va+4095,&out,2));
    assert(!genesis_paged_arena_map(&space,va,3,0,0));
    assert(!genesis_paged_arena_map(&space,va+8192,7,0,0));
    assert(space.arena.pool.live==2 && space.arena.pool.free_pages==13);
    assert(genesis_paged_arena_unmap(&space,va));
    assert(!genesis_paged_arena_read(&space,va,&out,1));
    assert(!genesis_paged_arena_unmap(&space,va));
    assert(genesis_paged_arena_unmap(&space,va+4096));
    for(size_t i=0;i<10;++i) assert(genesis_paged_arena_map(&space,((uint64_t)i<<39)+va,3,&in,1));
    assert(genesis_paging_tree_tables(&space.tree)==31 && space.arena.pool.live==10);
    assert(!genesis_paged_arena_map(&space,(UINT64_C(10)<<39)+va,3,&in,1));
    assert(space.arena.pool.live==10 && space.arena.pool.free_pages==5 && genesis_paging_tree_tables(&space.tree)==31);
    for(size_t i=0;i<10;++i) {
        assert(genesis_paged_arena_read(&space,((uint64_t)i<<39)+va,&out,1)&&out==in);
        assert(genesis_paged_arena_unmap(&space,((uint64_t)i<<39)+va));
    }
    for(size_t i=0;i<1000;++i) {
        assert(genesis_paged_arena_map(&space,va,3,0,0));
        assert(genesis_paged_arena_read(&space,va,&out,1)&&out==0);
        assert(genesis_paged_arena_write(&space,va,&in,1));
        assert(genesis_paged_arena_unmap(&space,va));
    }
    assert(space.arena.pool.live==0 && space.arena.pool.free_pages==15 && genesis_paging_tree_tables(&space.tree)==1);
    for(size_t i=0;i<48*4096;++i) assert(bytes[i+1]==(i/4096<33?0xa5:0));
    assert(bytes[0]==0xa5 && bytes[sizeof(bytes)-1]==0xa5);
    puts("Paged arena: 1000 lifecycles and exhaustion rollback OK");
}
