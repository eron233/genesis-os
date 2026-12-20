#include <assert.h>
#include <stdio.h>
#include "boot_reservations.h"
static void put(uint8_t *p, uint64_t v, size_t n) {
    for (size_t i=0;i<n;++i) {p[i]=(uint8_t)v;v>>=8;}
}
int main(void) {
    uint8_t data[8192]={0};
    const uint32_t base=0x200000;
    const genesis_boot_snapshot_t s={data,sizeof(data),base};
    const genesis_plan_range_t image={0x100000,0x110000}, w={base,base+0x10000};
    genesis_boot_reservations_t r;
    genesis_memory_plan_t plan;
    put(data,(1u<<6)|(1u<<12),4);
    put(data+44,24,4);put(data+48,base+256,4);
    put(data+256,20,4);put(data+260,base,8);put(data+268,0x10000,8);put(data+276,1,4);
    put(data+88,base+0x4001,8);put(data+96,4096,4);put(data+100,800,4);put(data+104,1,4);
    data[108]=32;data[109]=1;
    data[110]=16;data[111]=8;data[112]=8;data[113]=8;data[114]=0;data[115]=8;
    assert(genesis_boot_memory_plan(s,base,image,w,0,0,&plan));
    assert(plan.available==13);
    assert(!genesis_memory_plan_contains(&plan,base+0x4000));
    assert(!genesis_memory_plan_contains(&plan,base+0x5000));
    put(data+88,UINT64_C(0x100000000),8);
    assert(genesis_boot_reservations(s,base,image,&r) && r.count==4);
    assert(r.ranges[3].begin==UINT64_C(0x100000000));
    assert(genesis_boot_memory_plan(s,base,image,w,0,0,&plan) && plan.available==15);
    data[109]=0;data[108]=8;put(data+110,base+4096,4);put(data+114,256,2);
    assert(genesis_boot_memory_plan(s,base,image,w,0,0,&plan) && plan.available==14);
    put(data+110,base+8192,4);
    assert(!genesis_boot_memory_plan(s,base,image,w,0,0,&plan) && plan.available==14);
    puts("Boot framebuffer integration: OK");
}
