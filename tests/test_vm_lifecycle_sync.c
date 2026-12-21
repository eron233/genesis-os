#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "vm_sync.h"

enum { WORKERS=8, CYCLES=500, PAGES=9 };
static genesis_vm_sync_t vm;
static uint8_t backing[PAGES*4096+2];
#define RUN(expected, expression) do { \
    genesis_vm_result_t r; \
    do { r=(expression); if (r==GENESIS_VM_BUSY) sched_yield(); } while (r==GENESIS_VM_BUSY); \
    assert(r==(expected)); \
} while (0)
static void *worker(void *arg) {
    const uint8_t value=*(const uint8_t *)arg;
    const uint64_t va=0x10000;
    for (size_t n=0;n<CYCLES;++n) {
        genesis_vm_space_t s;
        uint8_t out=255;
        RUN(GENESIS_VM_OK,genesis_vm_sync_create(&vm,&s));
        RUN(GENESIS_VM_REJECTED,genesis_vm_sync_map(&vm,s,va,GENESIS_VM_WRITE|GENESIS_VM_EXEC,0,0));
        RUN(GENESIS_VM_OK,genesis_vm_sync_map(&vm,s,va,GENESIS_VM_READ|GENESIS_VM_WRITE,0,0));
        RUN(GENESIS_VM_OK,genesis_vm_sync_read(&vm,s,va,&out,1));
        assert(out==0);
        RUN(GENESIS_VM_OK,genesis_vm_sync_write(&vm,s,va,&value,1));
        RUN(GENESIS_VM_OK,genesis_vm_sync_read(&vm,s,va,&out,1));
        assert(out==value);
        RUN(GENESIS_VM_REJECTED,genesis_vm_sync_check(&vm,s,va,GENESIS_VM_EXEC));
        RUN(GENESIS_VM_REJECTED,genesis_vm_sync_destroy(&vm,s));
        RUN(GENESIS_VM_OK,genesis_vm_sync_unmap(&vm,s,va));
        RUN(GENESIS_VM_OK,genesis_vm_sync_destroy(&vm,s));
        RUN(GENESIS_VM_REJECTED,genesis_vm_sync_read(&vm,s,va,&out,1));
        assert(out==value);
    }
    return NULL;
}
static genesis_vm_space_t shared;
static atomic_uint wins;
static void *same_mapping(void *unused) {
    (void)unused;
    genesis_vm_result_t r;
    do { r=genesis_vm_sync_map(&vm,shared,0x20000,GENESIS_VM_READ,0,0); if (r==GENESIS_VM_BUSY) sched_yield(); } while (r==GENESIS_VM_BUSY);
    if (r==GENESIS_VM_OK) atomic_fetch_add(&wins,1);
    else assert(r==GENESIS_VM_REJECTED);
    return NULL;
}
int main(void) {
    const genesis_memory_plan_t plan={.base=0x1000,.pages=PAGES,.available=8,.bitmap={503}};
    memset(backing,0xa5,sizeof(backing));
    assert(genesis_vm_sync_init(&vm,&plan,1,backing+1,PAGES*4096));
    genesis_vm_stats_t stats={99,99,99};
    atomic_store(&vm.gate,true);
    assert(genesis_vm_sync_stats(&vm,&stats)==GENESIS_VM_BUSY && stats.spaces==99);
    atomic_store(&vm.gate,false);
    pthread_t threads[WORKERS]; uint8_t ids[WORKERS];
    for (size_t i=0;i<WORKERS;++i) { ids[i]=(uint8_t)(i+1); assert(!pthread_create(&threads[i],NULL,worker,&ids[i])); }
    for (size_t i=0;i<WORKERS;++i) assert(!pthread_join(threads[i],NULL));
    RUN(GENESIS_VM_OK,genesis_vm_sync_create(&vm,&shared));
    atomic_init(&wins,0);
    for (size_t i=0;i<WORKERS;++i) assert(!pthread_create(&threads[i],NULL,same_mapping,NULL));
    for (size_t i=0;i<WORKERS;++i) assert(!pthread_join(threads[i],NULL));
    assert(atomic_load(&wins)==1);
    RUN(GENESIS_VM_OK,genesis_vm_sync_unmap(&vm,shared,0x20000));
    RUN(GENESIS_VM_OK,genesis_vm_sync_destroy(&vm,shared));
    RUN(GENESIS_VM_OK,genesis_vm_sync_stats(&vm,&stats));
    assert(stats.spaces==0 && stats.mappings==0 && stats.free_pages==8);
    for (size_t i=0;i<PAGES*4096;++i) assert(backing[i+1]==(i/4096==3?0xa5:0));
    assert(backing[0]==0xa5 && backing[sizeof(backing)-1]==0xa5);
    puts("VM sync: 4000 concurrent lifecycles; duplicate map rejected OK");
}
