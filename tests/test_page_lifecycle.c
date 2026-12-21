#include <assert.h>
#include <stdio.h>
#include "boot_reservations.h"
#include "page_leases.h"

static void put(uint8_t *p, uint64_t v, size_t n) {
    for (size_t i=0;i<n;++i) { p[i]=(uint8_t)v; v>>=8; }
}
static uint32_t rng=UINT32_C(0xabcdef12);
static uint32_t next(void) {
    rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5;
    return rng;
}
int main(void) {
    uint8_t data[8192]={0};
    const uint64_t base=0x200000;
    const genesis_boot_snapshot_t s={data,sizeof(data),base};
    const genesis_plan_range_t image={0x100000,0x110000}, w={base,base+0x40000};
    const genesis_plan_range_t extra={base+0x9001,base+0x9002};
    genesis_memory_plan_t plan;
    genesis_page_leases_t pool;
    /* One usable record, one reserved record, a module and a framebuffer. */
    put(data,(1u<<6)|(1u<<3)|(1u<<12),4);
    put(data+20,1,4);put(data+24,base+512,4);
    put(data+44,48,4);put(data+48,base+256,4);
    put(data+256,20,4);put(data+260,base,8);put(data+268,0x40000,8);put(data+276,1,4);
    put(data+280,20,4);put(data+284,base+0xc001,8);put(data+292,4096,8);put(data+300,2,4);
    put(data+512,base+0x4000,4);put(data+516,base+0x5001,4);put(data+520,base+4096,4);
    put(data+88,base+0x7001,8);put(data+96,4096,4);put(data+100,800,4);put(data+104,1,4);
    data[108]=32;data[109]=1;data[110]=16;data[111]=8;data[112]=8;data[113]=8;data[115]=8;
    assert(genesis_boot_memory_plan(s,(uint32_t)base,image,w,&extra,1,&plan));
    assert(plan.available==55);
    assert(!genesis_page_leases_init(&pool,&plan,0));
    assert(genesis_page_leases_init(&pool,&plan,1));
    genesis_page_lease_t old, fresh;
    assert(genesis_page_lease_take(&pool,1,&old));
    assert(genesis_page_lease_release(&pool,1,old));
    assert(genesis_page_leases_init(&pool,&plan,2));
    assert(genesis_page_lease_take(&pool,1,&fresh));
    assert(old.address==fresh.address && old.generation==fresh.generation && old.epoch!=fresh.epoch);
    assert(!genesis_page_lease_release(&pool,1,old));
    assert(genesis_page_lease_release(&pool,1,fresh));
    genesis_page_lease_t live[64]={0};
    size_t count=0;
    for (size_t step=0;step<10000;++step) {
        const uint64_t owner=1u+next()%7u;
        if (next()&1u) {
            genesis_page_lease_t x={0};
            bool ok=genesis_page_lease_take(&pool,owner,&x);
            assert(ok==(count<plan.available));
            if (ok) {
                assert(genesis_memory_plan_contains(&plan,x.address));
                size_t index=(size_t)((x.address-base)/GENESIS_PLAN_PAGE);
                assert(index<64 && !live[index].generation && x.epoch==2);
                live[index]=x;++count;
            }
        } else {
            size_t index=next()%64u;
            if (live[index].generation) {
                const genesis_page_lease_t x=live[index];
                assert(!genesis_page_lease_release(&pool,x.owner+1,x));
                assert(genesis_page_lease_release(&pool,x.owner,x));
                assert(!genesis_page_lease_release(&pool,x.owner,x));
                live[index]=(genesis_page_lease_t){0};--count;
            }
        }
        assert(pool.live==count && pool.free_pages+count==plan.available);
        for (size_t i=0;i<64;++i) {
            const bool expected=genesis_memory_plan_contains(&plan,base+i*GENESIS_PLAN_PAGE) && !live[i].generation;
            assert(((pool.free_bits[i/64u]>>(i%64u))&1u)==(uint64_t)expected);
        }
    }
    for (size_t i=0;i<64;++i) if (live[i].generation) assert(genesis_page_lease_release(&pool,live[i].owner,live[i]));
    assert(pool.live==0 && pool.free_pages==plan.available);
    puts("Page lifecycle: 10000 deterministic operations OK");
}
