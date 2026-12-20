#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "memory_inventory.h"

static void put(uint8_t *p, uint64_t v, size_t n) {
    for (size_t i = 0; i < n; ++i) { p[i] = (uint8_t)v; v >>= 8; }
}
static size_t record(uint8_t *p, uint64_t begin, uint64_t length, uint32_t type, size_t extra) {
    memset(p, 0, 24u + extra);
    put(p, 20u + extra, 4); put(p + 4, begin, 8);
    put(p + 12, length, 8); put(p + 20, type, 4);
    return 24u + extra;
}
int main(void) {
    uint8_t map[8192];
    genesis_memory_plan_t plan;
    const genesis_plan_range_t w = {0xff000, 0x106000};
    const genesis_plan_range_t occupied[] = {{0x102001,0x102002}};
    size_t n = record(map, 0xff000, 0x7000, 1, 4);
    n += record(map+n, 0x103fff, 2, 99, 0);
    n += record(map+n, 0x105000, 0, 2, 0);
    assert(genesis_memory_inventory(&plan,map,n,w,occupied,1));
    assert(plan.available == 3);
    assert(!genesis_memory_plan_contains(&plan,0xff000));
    assert(genesis_memory_plan_contains(&plan,0x100000));
    assert(genesis_memory_plan_contains(&plan,0x101000));
    assert(!genesis_memory_plan_contains(&plan,0x102000));
    assert(!genesis_memory_plan_contains(&plan,0x103000));
    assert(!genesis_memory_plan_contains(&plan,0x104000));
    assert(genesis_memory_plan_contains(&plan,0x105000));
    assert(!genesis_memory_inventory(&plan,map,n-1,w,occupied,1));
    assert(!genesis_memory_inventory(&plan,map,n,w,0,1));
    assert(plan.available == 3);
    n = record(map,UINT64_MAX-1,3,1,0);
    assert(!genesis_memory_inventory(&plan,map,n,w,0,0));
    assert(plan.available == 3);
    n = record(map,0x100000,0x6000,1,0);
    put(map,19,4);
    assert(!genesis_memory_inventory(&plan,map,n,w,0,0));
    n = 0;
    for (size_t i=0;i<128;++i) n+=record(map+n,0x100000,1,2,0);
    assert(!genesis_memory_inventory(&plan,map,n,w,0,0));
    n=0;
    for (size_t i=0;i<129;++i) n+=record(map+n,0,0,1,0);
    assert(!genesis_memory_inventory(&plan,map,n,w,0,0));
    assert(plan.available == 3);
    n=record(map,0x100000,0x6000,1,0);
    assert(genesis_memory_inventory(&plan,map,n,w,0,0));
    assert(plan.available == 6);
    puts("Memory inventory: OK");
    return 0;
}
