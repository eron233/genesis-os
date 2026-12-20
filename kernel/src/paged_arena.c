#include "paged_arena.h"
#define PAGE GENESIS_PLAN_PAGE

bool genesis_paged_arena_init(genesis_paged_arena_t *s, const genesis_memory_plan_t *plan,
    unsigned bits, uint64_t table_base, uint64_t owner, uint64_t epoch, uint8_t *bytes, size_t length) {
    uint64_t dummy;
    if (!s || !plan || !owner || !epoch || plan->pages<GENESIS_TABLE_LIMIT ||
        plan->pages>GENESIS_PLAN_MAX_PAGES || !plan->base || plan->base%PAGE ||
        plan->pages*PAGE>UINT64_MAX-plan->base ||
        !genesis_x86_table_link(bits,plan->base+(plan->pages-1u)*PAGE,&dummy) ||
        table_base<plan->base || table_base%PAGE) return false;
    const uint64_t first=(table_base-plan->base)/PAGE;
    if (first>plan->pages-GENESIS_TABLE_LIMIT) return false;
    /* Every table frame must already be excluded from data allocation. */
    for (size_t i=0;i<GENESIS_TABLE_LIMIT;++i) {
        const size_t n=(size_t)first+i;
        if (plan->bitmap[n/64u]&(UINT64_C(1)<<(n%64u))) return false;
    }
    if (!genesis_page_arena_init(&s->arena,plan,epoch,bytes,length)) return false;
    if (!genesis_paging_tree_init(&s->tree,bits,table_base)) return false;
    s->owner=owner;
    return true;
}
static bool resolve(const genesis_paged_arena_t *s, uint64_t va, unsigned access,
    size_t count, genesis_page_lease_t *lease) {
    uint64_t pa; unsigned permissions;
    if (!s || !s->owner || count>PAGE-va%PAGE ||
        !genesis_paging_tree_translate(&s->tree,va,&pa,&permissions) ||
        (permissions&access)!=access) return false;
    const uint64_t base=pa-pa%PAGE;
    for (size_t i=0;i<GENESIS_LEASE_MAX;++i) {
        const genesis_page_lease_t x=s->arena.pool.leases[i];
        if (x.address==base && x.owner==s->owner && x.generation && x.epoch==s->arena.pool.epoch) {
            *lease=x; return true;
        }
    }
    return false;
}
bool genesis_paged_arena_map(genesis_paged_arena_t *s, uint64_t va, unsigned permissions,
    const uint8_t *initial, size_t count) {
    genesis_x86_indices_t indices; uint64_t dummy; unsigned old;
    if (!s || !s->owner || va%PAGE || count>PAGE || (count&&!initial) ||
        !genesis_x86_user_indices(va,&indices) ||
        !genesis_x86_leaf_encode(s->tree.bits,s->arena.pool.base,permissions,&dummy) ||
        genesis_paging_tree_translate(&s->tree,va,&dummy,&old)) return false;
    genesis_page_lease_t lease;
    if (!genesis_page_arena_take(&s->arena,s->owner,&lease)) return false;
    if ((count&&!genesis_page_arena_write(&s->arena,s->owner,lease,0,initial,count)) ||
        !genesis_paging_tree_map(&s->tree,va,lease.address,permissions)) {
        (void)genesis_page_arena_release(&s->arena,s->owner,lease);
        return false;
    }
    return true;
}
bool genesis_paged_arena_unmap(genesis_paged_arena_t *s, uint64_t va) {
    genesis_page_lease_t lease;
    if (va%PAGE || !resolve(s,va,0,1,&lease) ||
        !genesis_paging_tree_unmap(&s->tree,va)) return false;
    /* Remove the logical mapping before returning its frame to the arena. */
    return genesis_page_arena_release(&s->arena,s->owner,lease);
}
bool genesis_paged_arena_read(const genesis_paged_arena_t *s, uint64_t va, uint8_t *out, size_t count) {
    genesis_page_lease_t lease;
    return resolve(s,va,GENESIS_X86_READ,count,&lease) &&
        genesis_page_arena_read(&s->arena,s->owner,lease,(size_t)(va%PAGE),out,count);
}
bool genesis_paged_arena_write(genesis_paged_arena_t *s, uint64_t va, const uint8_t *in, size_t count) {
    genesis_page_lease_t lease;
    return resolve(s,va,GENESIS_X86_WRITE,count,&lease) &&
        genesis_page_arena_write(&s->arena,s->owner,lease,(size_t)(va%PAGE),in,count);
}
