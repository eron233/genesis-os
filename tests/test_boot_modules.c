#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "boot_reservations.h"
static void put(uint8_t *p, uint64_t v, size_t n) {
    for (size_t i=0;i<n;++i) {p[i]=(uint8_t)v;v>>=8;}
}
int main(void) {
    uint8_t data[8192]={0};
    const uint32_t base=0x200000;
    const genesis_boot_snapshot_t s={data,sizeof(data),base};
    const genesis_plan_range_t image={0x100000,0x110000}, w={base,base+0x10000};
    const genesis_plan_range_t extra={base+0x9001,base+0x9002};
    genesis_boot_reservations_t r;
    genesis_memory_plan_t plan;
    put(data,(1u<<6)|(1u<<3),4);
    put(data+20,1,4);put(data+24,base+512,4);
    put(data+44,24,4);put(data+48,base+256,4);
    put(data+256,20,4);put(data+260,base,8);put(data+268,0x10000,8);put(data+276,1,4);
    put(data+512,base+0x4000,4);put(data+516,base+0x5001,4);put(data+520,base+4096,4);
    memcpy(data+4096,"module",7);
    assert(genesis_boot_reservations(s,base,image,&r) && r.count==6);
    assert(genesis_boot_memory_plan(s,base,image,w,&extra,1,&plan));
    assert(plan.available==11);
    for (size_t i=0;i<16;++i) {
        const bool free=i!=0 && i!=1 && i!=4 && i!=5 && i!=9;
        assert(genesis_memory_plan_contains(&plan,base+i*4096)==free);
    }
    put(data+20,17,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    put(data+20,1,4);put(data+24,base+8180,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    put(data+24,base+512,4);put(data+512,base,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    put(data+512,base+0x4000,4);put(data+516,base+0x4000,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    put(data+516,base+0x5001,4);put(data+520,base+8192,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    put(data+520,0,4);put(data+256,19,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    assert(plan.available==11);
    put(data+256,20,4);put(data+20,0,4);
    assert(genesis_boot_memory_plan(s,base,image,w,0,0,&plan) && plan.available==15);
    puts("Boot modules and composed plan: OK");
}
