#include "page_leases.h"

static uint64_t bit(size_t i) { return UINT64_C(1) << (i % 64u); }
static bool shape(uint64_t base, size_t pages) {
    return base && !(base % GENESIS_PLAN_PAGE) && pages && pages <= GENESIS_PLAN_MAX_PAGES &&
        pages * GENESIS_PLAN_PAGE <= UINT64_MAX - base;
}
bool genesis_page_leases_init(genesis_page_leases_t *p, const genesis_memory_plan_t *plan, uint64_t epoch) {
    if (!p || !plan || !epoch || !shape(plan->base,plan->pages)) return false;
    size_t available=0;
    for (size_t i=0;i<GENESIS_PLAN_MAX_PAGES;++i) {
        if (!(plan->bitmap[i/64u]&bit(i))) continue;
        if (i>=plan->pages) return false;
        ++available;
    }
    if (available!=plan->available) return false;
    p->base=plan->base; p->pages=plan->pages; p->free_pages=available;
    p->generation=0; p->epoch=epoch; p->live=0; p->cursor=0;
    for (size_t i=0;i<GENESIS_PLAN_MAX_PAGES/64u;++i) p->free_bits[i]=plan->bitmap[i];
    for (size_t i=0;i<GENESIS_LEASE_MAX;++i) p->leases[i]=(genesis_page_lease_t){0,0,0,0};
    return true;
}
bool genesis_page_lease_take(genesis_page_leases_t *p, uint64_t owner, genesis_page_lease_t *out) {
    if (!p || !out || !owner || !p->epoch || !shape(p->base,p->pages) || p->cursor>=p->pages ||
        !p->free_pages || p->live>=GENESIS_LEASE_MAX || p->generation==UINT64_MAX) return false;
    size_t slot=0;
    while (slot<GENESIS_LEASE_MAX && p->leases[slot].generation) ++slot;
    if (slot==GENESIS_LEASE_MAX) return false;
    for (size_t n=0;n<p->pages;++n) {
        const size_t i=(p->cursor+n)%p->pages;
        if (!(p->free_bits[i/64u]&bit(i))) continue;
        const genesis_page_lease_t lease={p->base+i*GENESIS_PLAN_PAGE,owner,p->generation+1u,p->epoch};
        p->free_bits[i/64u]&=~bit(i);
        --p->free_pages; ++p->live; p->generation=lease.generation;
        p->cursor=(i+1u)%p->pages;
        p->leases[slot]=lease; *out=lease;
        return true;
    }
    return false;
}
bool genesis_page_lease_release(genesis_page_leases_t *p, uint64_t owner, genesis_page_lease_t lease) {
    if (!p || !owner || owner!=lease.owner || !lease.generation || !p->epoch || lease.epoch!=p->epoch || !shape(p->base,p->pages) ||
        !p->live || lease.address<p->base || lease.address%GENESIS_PLAN_PAGE) return false;
    const uint64_t i=(lease.address-p->base)/GENESIS_PLAN_PAGE;
    if (i>=p->pages || (p->free_bits[i/64u]&bit(i))) return false;
    for (size_t slot=0;slot<GENESIS_LEASE_MAX;++slot) {
        const genesis_page_lease_t old=p->leases[slot];
        if (old.address!=lease.address || old.owner!=owner || old.generation!=lease.generation || old.epoch!=lease.epoch) continue;
        p->leases[slot]=(genesis_page_lease_t){0,0,0,0};
        p->free_bits[i/64u]|=bit(i); ++p->free_pages; --p->live;
        return true;
    }
    return false;
}
