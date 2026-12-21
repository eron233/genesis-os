#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "page_arena.h"

int main(void) {
    genesis_memory_plan_t plan={.base=0x1000,.pages=3,.available=2,.bitmap={5}};
    genesis_page_arena_t arena;
    uint8_t storage[3*4096+2], input[4096], output[4096];
    memset(storage,0xa5,sizeof(storage)); memset(input,0x77,sizeof(input));
    uint8_t *bytes=storage+1;
    assert(!genesis_page_arena_init(&arena,&plan,1,bytes,3*4096-1));
    assert(genesis_page_arena_init(&arena,&plan,1,bytes,3*4096));
    genesis_page_lease_t a,b,c;
    assert(genesis_page_arena_take(&arena,1,&a) && a.address==0x1000);
    assert(genesis_page_arena_read(&arena,1,a,0,output,sizeof(output)));
    for(size_t i=0;i<sizeof(output);++i) assert(output[i]==0);
    assert(genesis_page_arena_write(&arena,1,a,0,input,sizeof(input)));
    assert(!genesis_page_arena_write(&arena,2,a,0,input,1));
    assert(!genesis_page_arena_write(&arena,1,a,4095,input,2));
    assert(!genesis_page_arena_write(&arena,1,a,SIZE_MAX,input,1));
    assert(!genesis_page_arena_read(&arena,1,a,0,0,1));
    assert(genesis_page_arena_read(&arena,1,a,4096,0,0));
    assert(!genesis_page_arena_release(&arena,2,a));
    assert(genesis_page_arena_read(&arena,1,a,0,output,sizeof(output)) && !memcmp(output,input,sizeof(input)));
    assert(genesis_page_arena_take(&arena,2,&b) && b.address==0x3000);
    assert(!genesis_page_arena_take(&arena,3,&c));
    assert(genesis_page_arena_release(&arena,1,a));
    for(size_t i=0;i<4096;++i) assert(bytes[i]==0);
    assert(!genesis_page_arena_read(&arena,1,a,0,output,1));
    assert(!genesis_page_arena_release(&arena,1,a));
    assert(genesis_page_arena_take(&arena,3,&c) && c.address==a.address && c.generation!=a.generation);
    assert(!genesis_page_arena_write(&arena,1,a,0,input,1));
    assert(genesis_page_arena_read(&arena,3,c,0,output,sizeof(output)));
    for(size_t i=0;i<sizeof(output);++i) assert(output[i]==0);
    for(size_t i=4096;i<8192;++i) assert(bytes[i]==0xa5);
    assert(storage[0]==0xa5 && storage[sizeof(storage)-1]==0xa5);
    assert(genesis_page_arena_release(&arena,3,c));
    assert(genesis_page_arena_release(&arena,2,b));
    assert(arena.pool.live==0 && arena.pool.free_pages==2);
    puts("Page arena: OK");
}
