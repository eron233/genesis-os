#include "page_arena_sync.h"

static bool enter(genesis_page_arena_sync_t *s) {
    bool expected=false;
    return atomic_compare_exchange_strong_explicit(&s->gate,&expected,true,memory_order_acquire,memory_order_relaxed);
}
static genesis_arena_result_t leave(genesis_page_arena_sync_t *s, bool ok) {
    atomic_store_explicit(&s->gate,false,memory_order_release);
    return ok ? GENESIS_ARENA_OK : GENESIS_ARENA_REJECTED;
}
bool genesis_page_arena_sync_init(genesis_page_arena_sync_t *s, const genesis_memory_plan_t *plan,
    uint64_t epoch, uint8_t *bytes, size_t length) {
    if (!s || !genesis_page_arena_init(&s->arena,plan,epoch,bytes,length)) return false;
    atomic_init(&s->gate,false);
    return true;
}
genesis_arena_result_t genesis_page_arena_sync_take(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t *out) {
    if (!s || !out) return GENESIS_ARENA_REJECTED;
    if (!enter(s)) return GENESIS_ARENA_BUSY;
    return leave(s,genesis_page_arena_take(&s->arena,owner,out));
}
genesis_arena_result_t genesis_page_arena_sync_release(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease) {
    if (!s) return GENESIS_ARENA_REJECTED;
    if (!enter(s)) return GENESIS_ARENA_BUSY;
    return leave(s,genesis_page_arena_release(&s->arena,owner,lease));
}
genesis_arena_result_t genesis_page_arena_sync_read(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, uint8_t *out, size_t count) {
    if (!s) return GENESIS_ARENA_REJECTED;
    if (!enter(s)) return GENESIS_ARENA_BUSY;
    return leave(s,genesis_page_arena_read(&s->arena,owner,lease,offset,out,count));
}
genesis_arena_result_t genesis_page_arena_sync_write(genesis_page_arena_sync_t *s, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, const uint8_t *in, size_t count) {
    if (!s) return GENESIS_ARENA_REJECTED;
    if (!enter(s)) return GENESIS_ARENA_BUSY;
    return leave(s,genesis_page_arena_write(&s->arena,owner,lease,offset,in,count));
}
genesis_arena_result_t genesis_page_arena_sync_stats(genesis_page_arena_sync_t *s, genesis_arena_stats_t *out) {
    if (!s || !out) return GENESIS_ARENA_REJECTED;
    if (!enter(s)) return GENESIS_ARENA_BUSY;
    out->live=s->arena.pool.live; out->free_pages=s->arena.pool.free_pages;
    return leave(s,true);
}
