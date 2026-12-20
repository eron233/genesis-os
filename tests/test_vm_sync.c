#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "vm_sync.h"

enum { THREADS=8, CYCLES=500, PAGES=9 };
static genesis_vm_sync_t vm;
static uint8_t backing[PAGES*4096];
static const uint64_t va=0x10000;
#define RUN(expr, expected) do { genesis_vm_result_t r; \
    do { r=(expr); if (r==GENESIS_VM_BUSY) sched_yield(); } while (r==GENESIS_VM_BUSY); \
    assert(r==(expected)); } while (0)
static void *worker(void *arg) {
    const uint8_t tag=*(const uint8_t *)arg;
    genesis_vm_space_t s;
    uint8_t data[4096], out[4096];
    memset(data,tag,sizeof(data));
    RUN(genesis_vm_sync_create(&vm,&s),GENESIS_VM_OK);
    for (size_t i=0;i<CYCLES;++i) {
        RUN(genesis_vm_sync_map(&vm,s,va,GENESIS_VM_READ|GENESIS_VM_WRITE,0,0),GENESIS_VM_OK);
        RUN(genesis_vm_sync_read(&vm,s,va,out,sizeof(out)),GENESIS_VM_OK);
        for (size_t j=0;j<sizeof(out);++j) assert(out[j]==0);
        RUN(genesis_vm_sync_write(&vm,s,va,data,sizeof(data)),GENESIS_VM_OK);
        RUN(genesis_vm_sync_read(&vm,s,va,out,sizeof(out)),GENESIS_VM_OK);
        assert(!memcmp(out,data,sizeof(out)));
        RUN(genesis_vm_sync_destroy(&vm,s),GENESIS_VM_REJECTED);
        RUN(genesis_vm_sync_unmap(&vm,s,va),GENESIS_VM_OK);
        RUN(genesis_vm_sync_read(&vm,s,va,out,1),GENESIS_VM_REJECTED);
    }
    RUN(genesis_vm_sync_destroy(&vm,s),GENESIS_VM_OK);
    return NULL;
}
static genesis_vm_space_t shared;
static atomic_uint winners;
static void *compete(void *arg) {
    (void)arg;
    genesis_vm_result_t r;
    do { r=genesis_vm_sync_map(&vm,shared,va,GENESIS_VM_READ,0,0); if (r==GENESIS_VM_BUSY) sched_yield(); } while (r==GENESIS_VM_BUSY);
    if (r==GENESIS_VM_OK) atomic_fetch_add(&winners,1);
    else assert(r==GENESIS_VM_REJECTED);
    return NULL;
}
int main(void) {
    const genesis_memory_plan_t plan={.base=0x1000,.pages=PAGES,.available=8,.bitmap={0x1ef}};
    memset(backing,0xa5,sizeof(backing));
    assert(genesis_vm_sync_init(&vm,&plan,1,backing,sizeof(backing)));
    genesis_vm_stats_t stats={99,99,99};
    atomic_store(&vm.gate,true);
    assert(genesis_vm_sync_stats(&vm,&stats)==GENESIS_VM_BUSY && stats.spaces==99);
    atomic_store(&vm.gate,false);
    pthread_t threads[THREADS]; uint8_t tags[THREADS];
    for (size_t i=0;i<THREADS;++i) { tags[i]=(uint8_t)(i+1); assert(!pthread_create(&threads[i],NULL,worker,&tags[i])); }
    for (size_t i=0;i<THREADS;++i) assert(!pthread_join(threads[i],NULL));
    RUN(genesis_vm_sync_stats(&vm,&stats),GENESIS_VM_OK);
    assert(stats.spaces==0 && stats.mappings==0 && stats.free_pages==8);
    RUN(genesis_vm_sync_create(&vm,&shared),GENESIS_VM_OK);
    atomic_init(&winners,0);
    for (size_t i=0;i<THREADS;++i) assert(!pthread_create(&threads[i],NULL,compete,NULL));
    for (size_t i=0;i<THREADS;++i) assert(!pthread_join(threads[i],NULL));
    assert(atomic_load(&winners)==1);
    RUN(genesis_vm_sync_check(&vm,shared,va,GENESIS_VM_READ),GENESIS_VM_OK);
    RUN(genesis_vm_sync_check(&vm,shared,va,GENESIS_VM_WRITE),GENESIS_VM_REJECTED);
    RUN(genesis_vm_sync_unmap(&vm,shared,va),GENESIS_VM_OK);
    RUN(genesis_vm_sync_destroy(&vm,shared),GENESIS_VM_OK);
    for (size_t i=0;i<sizeof(backing);++i) assert(backing[i]==(i/4096==4?0xa5:0));
    puts("VM sync: 4000 concurrent lifecycles and duplicate-map race OK");
}
