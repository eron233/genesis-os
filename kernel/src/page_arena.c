#include "page_arena.h"

static bool index_of(const genesis_page_arena_t *a, uint64_t address, size_t *index) {
    if (!a || !a->bytes || address<a->pool.base || address%GENESIS_PLAN_PAGE) return false;
    const uint64_t delta=address-a->pool.base;
    if (delta/GENESIS_PLAN_PAGE>=a->pool.pages || delta>a->length ||
        GENESIS_PLAN_PAGE>a->length-(size_t)delta) return false;
    *index=(size_t)delta;
    return true;
}
static bool live(const genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease) {
    if (!a || !owner || owner!=lease.owner || !lease.generation || !a->pool.epoch ||
        lease.epoch!=a->pool.epoch) return false;
    for (size_t i=0;i<GENESIS_LEASE_MAX;++i) {
        const genesis_page_lease_t x=a->pool.leases[i];
        if (x.address==lease.address && x.owner==owner && x.generation==lease.generation &&
            x.epoch==lease.epoch) return true;
    }
    return false;
}
static void wipe(uint8_t *p) {
    volatile uint8_t *v=p;
    for (size_t i=0;i<GENESIS_PLAN_PAGE;++i) v[i]=0;
}
bool genesis_page_arena_init(genesis_page_arena_t *a, const genesis_memory_plan_t *plan,
    uint64_t epoch, uint8_t *bytes, size_t length) {
    if (!a || !plan || !bytes || !plan->pages || plan->pages>GENESIS_PLAN_MAX_PAGES ||
        length!=plan->pages*GENESIS_PLAN_PAGE) return false;
    if (!genesis_page_leases_init(&a->pool,plan,epoch)) return false;
    a->bytes=bytes; a->length=length;
    return true;
}
bool genesis_page_arena_take(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t *out) {
    if (!a || !out || !a->bytes || !a->pool.pages || a->pool.pages>GENESIS_PLAN_MAX_PAGES ||
        a->length!=a->pool.pages*GENESIS_PLAN_PAGE) return false;
    genesis_page_lease_t lease;
    if (!genesis_page_lease_take(&a->pool,owner,&lease)) return false;
    size_t i;
    if (!index_of(a,lease.address,&i)) {
        (void)genesis_page_lease_release(&a->pool,owner,lease);
        return false;
    }
    wipe(a->bytes+i);
    *out=lease;
    return true;
}
bool genesis_page_arena_release(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease) {
    size_t i;
    if (!live(a,owner,lease) || !index_of(a,lease.address,&i)) return false;
    /* Serialized operation: the page cannot be taken again until after wipe. */
    if (!genesis_page_lease_release(&a->pool,owner,lease)) return false;
    wipe(a->bytes+i);
    return true;
}
static bool io_index(const genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, size_t count, size_t *index) {
    if (offset>GENESIS_PLAN_PAGE || count>GENESIS_PLAN_PAGE-offset ||
        !live(a,owner,lease) || !index_of(a,lease.address,index)) return false;
    *index+=offset;
    return true;
}
bool genesis_page_arena_read(const genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, uint8_t *out, size_t count) {
    size_t i;
    if ((count && !out) || !io_index(a,owner,lease,offset,count,&i)) return false;
    for (size_t j=0;j<count;++j) out[j]=a->bytes[i+j];
    return true;
}
bool genesis_page_arena_write(genesis_page_arena_t *a, uint64_t owner, genesis_page_lease_t lease,
    size_t offset, const uint8_t *in, size_t count) {
    size_t i;
    if ((count && !in) || !io_index(a,owner,lease,offset,count,&i)) return false;
    for (size_t j=0;j<count;++j) a->bytes[i+j]=in[j];
    return true;
}
