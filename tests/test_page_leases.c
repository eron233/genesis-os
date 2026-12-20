#include <assert.h>
#include <stdio.h>
#include "page_leases.h"

int main(void) {
    genesis_memory_plan_t plan={.base=0x1000,.pages=4,.available=2,.bitmap={5}};
    genesis_page_leases_t pool;
    genesis_page_lease_t a,b,c;
    assert(genesis_page_leases_init(&pool,&plan,1));
    assert(!genesis_page_lease_take(&pool,0,&a));
    assert(genesis_page_lease_take(&pool,1,&a) && a.address==0x1000);
    assert(genesis_page_lease_take(&pool,2,&b) && b.address==0x3000);
    assert(!genesis_page_lease_take(&pool,1,&b) && b.address==0x3000);
    assert(!genesis_page_lease_release(&pool,2,a));
    c=a;c.address=0x2000;
    assert(!genesis_page_lease_release(&pool,1,c));
    assert(genesis_page_lease_release(&pool,1,a));
    assert(!genesis_page_lease_release(&pool,1,a));
    assert(genesis_page_lease_take(&pool,1,&c) && c.address==a.address && c.generation!=a.generation);
    assert(!genesis_page_lease_release(&pool,1,a));
    assert(genesis_page_lease_release(&pool,1,c));
    assert(genesis_page_lease_release(&pool,2,b));
    assert(pool.free_pages==2 && pool.live==0);
    plan.bitmap[0]|=16;
    assert(!genesis_page_leases_init(&pool,&plan,1) && pool.free_pages==2);
    plan.bitmap[0]=5;plan.available=3;
    assert(!genesis_page_leases_init(&pool,&plan,1));
    plan.available=2;
    pool.generation=UINT64_MAX;
    assert(!genesis_page_lease_take(&pool,1,&a));
    plan.pages=512;plan.available=512;
    for(size_t i=0;i<8;++i) plan.bitmap[i]=UINT64_MAX;
    assert(genesis_page_leases_init(&pool,&plan,2));
    genesis_page_lease_t live[GENESIS_LEASE_MAX];
    for(size_t i=0;i<GENESIS_LEASE_MAX;++i) {
        assert(genesis_page_lease_take(&pool,3,&live[i]));
        assert(live[i].address==plan.base+i*GENESIS_PLAN_PAGE);
    }
    assert(!genesis_page_lease_take(&pool,3,&a));
    for(size_t i=0;i<GENESIS_LEASE_MAX;++i) assert(genesis_page_lease_release(&pool,3,live[i]));
    assert(pool.free_pages==512 && pool.live==0);
    puts("Page leases: OK");
}
