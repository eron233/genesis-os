#include <assert.h>
#include <stdio.h>
#include "memory_plan.h"

int main(void) {
    genesis_memory_plan_t p;
    const genesis_plan_range_t w = {0x1000, 0x9000};
    const genesis_plan_range_t usable[] = {{0x1001,0x7000},{0x3000,0x9000},{0x3000,0x9000}};
    const genesis_plan_range_t reserved[] = {{0x3fff,0x4001},{0x8000,0x8001},{0x8000,0x8001}};
    assert(genesis_memory_plan_build(&p,w,usable,3,reserved,3));
    assert(p.pages == 8 && p.available == 4);
    for (uint64_t a = w.begin; a < w.end; a += GENESIS_PLAN_PAGE) {
        const bool expected = a == 0x2000 || a == 0x5000 || a == 0x6000 || a == 0x7000;
        assert(genesis_memory_plan_contains(&p,a) == expected);
    }
    assert(!genesis_memory_plan_contains(&p,0x2001));
    assert(!genesis_memory_plan_contains(&p,0x9000));
    const genesis_plan_range_t invalid = {9,8};
    assert(!genesis_memory_plan_build(&p,w,&invalid,1,0,0));
    assert(!genesis_memory_plan_build(&p,w,usable,3,0,1));
    assert(!genesis_memory_plan_build(&p,w,usable,129,0,0));
    assert(p.available == 4 && genesis_memory_plan_contains(&p,0x2000));
    const genesis_plan_range_t full = {0x1000,0x1000 + GENESIS_PLAN_PAGE * GENESIS_PLAN_MAX_PAGES};
    assert(genesis_memory_plan_build(&p,full,&full,1,0,0));
    assert(p.available == GENESIS_PLAN_MAX_PAGES);
    assert(genesis_memory_plan_contains(&p,full.end - GENESIS_PLAN_PAGE));
    assert(!genesis_memory_plan_contains(&p,full.end));
    const genesis_plan_range_t high = {UINT64_MAX - 8191u, UINT64_MAX - 4095u};
    assert(genesis_memory_plan_build(&p,high,&high,1,0,0));
    assert(p.available == 1 && genesis_memory_plan_contains(&p,high.begin));
    assert(genesis_memory_plan_build(&p,w,0,0,0,0));
    assert(p.available == 0);
    puts("Memory plan: OK");
    return 0;
}
