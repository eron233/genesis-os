#include "vm_sync.h"

static bool enter(genesis_vm_sync_t *s) {
    bool expected=false;
    return atomic_compare_exchange_strong_explicit(&s->gate,&expected,true,memory_order_acquire,memory_order_relaxed);
}
static genesis_vm_result_t leave(genesis_vm_sync_t *s, bool ok) {
    atomic_store_explicit(&s->gate,false,memory_order_release);
    return ok ? GENESIS_VM_OK : GENESIS_VM_REJECTED;
}
bool genesis_vm_sync_init(genesis_vm_sync_t *s, const genesis_memory_plan_t *plan, uint64_t epoch, uint8_t *bytes, size_t length) {
    if (!s || !genesis_vm_init(&s->model,plan,epoch,bytes,length)) return false;
    atomic_init(&s->gate,false);
    return true;
}
#define GUARD() do { if (!s) return GENESIS_VM_REJECTED; if (!enter(s)) return GENESIS_VM_BUSY; } while (0)
genesis_vm_result_t genesis_vm_sync_create(genesis_vm_sync_t *s, genesis_vm_space_t *out) {
    GUARD(); return leave(s,genesis_vm_create(&s->model,out));
}
genesis_vm_result_t genesis_vm_sync_destroy(genesis_vm_sync_t *s, genesis_vm_space_t space) {
    GUARD(); return leave(s,genesis_vm_destroy(&s->model,space));
}
genesis_vm_result_t genesis_vm_sync_map(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, unsigned permissions, const uint8_t *initial, size_t count) {
    GUARD(); return leave(s,genesis_vm_map(&s->model,space,address,permissions,initial,count));
}
genesis_vm_result_t genesis_vm_sync_unmap(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address) {
    GUARD(); return leave(s,genesis_vm_unmap(&s->model,space,address));
}
genesis_vm_result_t genesis_vm_sync_check(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, unsigned access) {
    GUARD(); return leave(s,genesis_vm_check(&s->model,space,address,access));
}
genesis_vm_result_t genesis_vm_sync_read(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, uint8_t *out, size_t count) {
    GUARD(); return leave(s,genesis_vm_read(&s->model,space,address,out,count));
}
genesis_vm_result_t genesis_vm_sync_write(genesis_vm_sync_t *s, genesis_vm_space_t space, uint64_t address, const uint8_t *in, size_t count) {
    GUARD(); return leave(s,genesis_vm_write(&s->model,space,address,in,count));
}
genesis_vm_result_t genesis_vm_sync_stats(genesis_vm_sync_t *s, genesis_vm_stats_t *out) {
    if (!out) return GENESIS_VM_REJECTED;
    GUARD();
    genesis_vm_stats_t stats={0,0,s->model.arena.pool.free_pages};
    for (size_t i=0;i<GENESIS_VM_SPACES;++i) if (s->model.spaces[i]) ++stats.spaces;
    for (size_t i=0;i<GENESIS_VM_MAPS;++i) if (s->model.mappings[i].space) ++stats.mappings;
    *out=stats;
    return leave(s,true);
}
#undef GUARD
