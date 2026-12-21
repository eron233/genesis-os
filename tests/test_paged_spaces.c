#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paged_spaces.h"
static genesis_paged_spaces_t vm;
static uint8_t bytes[48*4096+2];
int main(void) {
    genesis_memory_plan_t plan={.base=0x100000,.pages=48,.available=15,.bitmap={UINT64_C(0xfffe00000000)}};
    genesis_paged_id_t x,y,z,w,old;
    const uint64_t va=0x10000;
    const uint8_t a=7,b=9;uint8_t out=0;
    memset(bytes,0xa5,sizeof(bytes));
    assert(!genesis_paged_spaces_init(&vm,&plan,48,plan.base+8192,1,bytes+1,sizeof(bytes)-2));
    assert(genesis_paged_spaces_init(&vm,&plan,48,plan.base,1,bytes+1,sizeof(bytes)-2));
    assert(genesis_paged_spaces_create(&vm,&x)&&genesis_paged_spaces_create(&vm,&y));
    assert(genesis_paged_spaces_create(&vm,&z)&&genesis_paged_spaces_create(&vm,&w));
    assert(!genesis_paged_spaces_create(&vm,&old));
    assert(genesis_paged_spaces_map(&vm,x,va,3,&a,1));
    assert(genesis_paged_spaces_map(&vm,y,va,1,&b,1));
    assert(genesis_paged_spaces_read(&vm,x,va,&out,1)&&out==a);
    assert(genesis_paged_spaces_read(&vm,y,va,&out,1)&&out==b);
    assert(!genesis_paged_spaces_write(&vm,y,va,&a,1));
    assert(!genesis_paged_spaces_map(&vm,x,va,3,0,0));
    assert(!genesis_paged_spaces_map(&vm,x,va+4096,7,0,0));
    assert(!genesis_paged_spaces_read(&vm,z,va,&out,1));
    for(size_t i=1;i<8;++i) assert(genesis_paged_spaces_map(&vm,x,((uint64_t)i<<39)+va,3,&a,1));
    assert(!genesis_paged_spaces_map(&vm,x,(UINT64_C(8)<<39)+va,3,0,0));
    assert(vm.arena.pool.live==9&&vm.arena.pool.free_pages==6);
    assert(genesis_paging_pool_used(&vm.tables)==31);
    assert(genesis_paged_spaces_destroy(&vm,x));old=x;
    assert(genesis_paging_pool_used(&vm.tables)==6);
    assert(vm.arena.pool.live==1&&vm.arena.pool.free_pages==14);
    assert(genesis_paged_spaces_read(&vm,y,va,&out,1)&&out==b);
    assert(genesis_paged_spaces_create(&vm,&x)&&x.id!=old.id);
    assert(!genesis_paged_spaces_map(&vm,old,va,3,0,0));
    for(size_t i=0;i<14;++i) assert(genesis_paged_spaces_map(&vm,x,va+i*4096,3,0,0));
    assert(!genesis_paged_spaces_map(&vm,z,va,3,0,0));
    assert(genesis_paged_spaces_destroy(&vm,x));
    assert(genesis_paged_spaces_destroy(&vm,y));
    assert(genesis_paged_spaces_destroy(&vm,z)&&genesis_paged_spaces_destroy(&vm,w));
    for(size_t i=0;i<1000;++i) {
        assert(genesis_paged_spaces_create(&vm,&x)&&genesis_paged_spaces_create(&vm,&y));
        assert(genesis_paged_spaces_map(&vm,x,va,3,&a,1));
        assert(genesis_paged_spaces_map(&vm,y,va,3,0,0));
        assert(genesis_paged_spaces_read(&vm,y,va,&out,1)&&out==0);
        assert(genesis_paged_spaces_write(&vm,y,va,&b,1));
        assert(genesis_paged_spaces_read(&vm,x,va,&out,1)&&out==a);
        assert(genesis_paged_spaces_unmap(&vm,y,va));
        assert(!genesis_paged_spaces_read(&vm,y,va,&out,1));
        assert(genesis_paged_spaces_destroy(&vm,y)&&genesis_paged_spaces_destroy(&vm,x));
        assert(vm.arena.pool.live==0&&vm.arena.pool.free_pages==15);
    }
    for(size_t i=0;i<48*4096;++i) assert(bytes[i+1]==(i/4096<33?0xa5:0));
    assert(bytes[0]==0xa5&&bytes[sizeof(bytes)-1]==0xa5);
    assert(genesis_paging_pool_used(&vm.tables)==0);
    puts("Paged spaces: 1000 dual-space lifecycles OK");
}
