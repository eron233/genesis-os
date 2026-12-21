#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "page_arena_sync.h"

enum { THREADS=8, ITERATIONS=1000, PAGES=5 };
static genesis_page_arena_sync_t arena;
static uint8_t backing[PAGES*4096+2];
static atomic_uint active;
#define RETRY(result, expression) do { \
    do { (result)=(expression); if ((result)==GENESIS_ARENA_BUSY) sched_yield(); } \
    while ((result)==GENESIS_ARENA_BUSY); \
} while (0)
static void *worker(void *arg) {
    const uint64_t owner=*(const uint64_t *)arg;
    uint8_t in[4096], out[4096];
    memset(in,(int)owner,sizeof(in));
    for (size_t n=0;n<ITERATIONS;++n) {
        genesis_page_lease_t lease;
        genesis_arena_result_t r;
        do {
            r=genesis_page_arena_sync_take(&arena,owner,&lease);
            if (r!=GENESIS_ARENA_OK) sched_yield();
        } while (r!=GENESIS_ARENA_OK);
        assert(lease.address>=0x1000 && lease.address<0x6000 && lease.address!=0x3000);
        unsigned mask=1u<<((lease.address-0x1000)/4096);
        assert(!(atomic_fetch_or(&active,mask)&mask));
        RETRY(r,genesis_page_arena_sync_read(&arena,owner,lease,0,out,sizeof(out)));
        assert(r==GENESIS_ARENA_OK);
        for (size_t i=0;i<sizeof(out);++i) assert(out[i]==0);
        RETRY(r,genesis_page_arena_sync_write(&arena,owner,lease,0,in,sizeof(in)));
        assert(r==GENESIS_ARENA_OK);
        RETRY(r,genesis_page_arena_sync_read(&arena,owner+THREADS,lease,0,out,1));
        assert(r==GENESIS_ARENA_REJECTED);
        RETRY(r,genesis_page_arena_sync_read(&arena,owner,lease,0,out,sizeof(out)));
        assert(r==GENESIS_ARENA_OK && !memcmp(in,out,sizeof(out)));
        assert(atomic_fetch_and(&active,~mask)&mask);
        RETRY(r,genesis_page_arena_sync_release(&arena,owner,lease));
        assert(r==GENESIS_ARENA_OK);
        RETRY(r,genesis_page_arena_sync_read(&arena,owner,lease,0,out,1));
        assert(r==GENESIS_ARENA_REJECTED);
    }
    return NULL;
}
int main(void) {
    const genesis_memory_plan_t plan={.base=0x1000,.pages=PAGES,.available=4,.bitmap={27}};
    memset(backing,0xa5,sizeof(backing));
    assert(genesis_page_arena_sync_init(&arena,&plan,1,backing+1,PAGES*4096));
    atomic_init(&active,0);
    genesis_arena_stats_t stats={99,99};
    /* Deterministic contention test before publishing to workers. */
    atomic_store(&arena.gate,true);
    assert(genesis_page_arena_sync_stats(&arena,&stats)==GENESIS_ARENA_BUSY && stats.live==99);
    atomic_store(&arena.gate,false);
    assert(genesis_page_arena_sync_stats(&arena,&stats)==GENESIS_ARENA_OK && stats.free_pages==4);
    pthread_t threads[THREADS]; uint64_t owners[THREADS];
    for (size_t i=0;i<THREADS;++i) { owners[i]=i+1; assert(!pthread_create(&threads[i],NULL,worker,&owners[i])); }
    for (size_t i=0;i<THREADS;++i) assert(!pthread_join(threads[i],NULL));
    assert(genesis_page_arena_sync_stats(&arena,&stats)==GENESIS_ARENA_OK && stats.live==0 && stats.free_pages==4);
    assert(atomic_load(&active)==0);
    for (size_t i=0;i<PAGES*4096;++i) assert(backing[i+1]==(i/4096==2?0xa5:0));
    assert(backing[0]==0xa5 && backing[sizeof(backing)-1]==0xa5);
    puts("Page arena sync: 8000 concurrent lifecycles OK");
}
