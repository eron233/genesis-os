#include "paged_spaces.h"
#define PAGE GENESIS_PLAN_PAGE
#define TABLE_PAGES (GENESIS_PAGED_SPACES*GENESIS_TABLE_LIMIT)
static size_t find_space(const genesis_paged_spaces_t *s, genesis_paged_id_t id) {
    if (s && id.id && id.epoch && id.epoch==s->epoch)
        for(size_t i=0;i<GENESIS_PAGED_SPACES;++i) if(s->ids[i]==id.id) return i;
    return GENESIS_PAGED_SPACES;
}
static size_t find_record(const genesis_paged_spaces_t *s,uint64_t id,uint64_t va) {
    for(size_t i=0;i<GENESIS_LEASE_MAX;++i)
        if(s->records[i].id==id && s->records[i].va==va) return i;
    return GENESIS_LEASE_MAX;
}
bool genesis_paged_spaces_init(genesis_paged_spaces_t *s,const genesis_memory_plan_t *plan,
    unsigned bits,uint64_t table_base,uint64_t epoch,uint8_t *bytes,size_t length) {
    uint64_t dummy;
    if(!s||!plan||!epoch||plan->pages<TABLE_PAGES||plan->pages>GENESIS_PLAN_MAX_PAGES||
        !plan->base||plan->base%PAGE||plan->pages*PAGE>UINT64_MAX-plan->base||
        !genesis_x86_table_link(bits,plan->base+(plan->pages-1u)*PAGE,&dummy)||
        table_base<plan->base||table_base%PAGE) return false;
    const uint64_t first=(table_base-plan->base)/PAGE;
    if(first>plan->pages-TABLE_PAGES) return false;
    for(size_t i=0;i<TABLE_PAGES;++i) {
        const size_t n=(size_t)first+i;
        if(plan->bitmap[n/64u]&(UINT64_C(1)<<(n%64u))) return false;
    }
    if(!genesis_page_arena_init(&s->arena,plan,epoch,bytes,length)) return false;
    for(size_t i=0;i<GENESIS_PAGED_SPACES;++i) {
        if(!genesis_paging_tree_init(&s->trees[i],bits,table_base+i*GENESIS_TABLE_LIMIT*PAGE)) return false;
        s->ids[i]=0;
    }
    for(size_t i=0;i<GENESIS_LEASE_MAX;++i) s->records[i].id=0;
    s->epoch=epoch;s->next_id=0;return true;
}
bool genesis_paged_spaces_create(genesis_paged_spaces_t *s,genesis_paged_id_t *out) {
    if(!s||!out||!s->epoch||s->next_id==UINT64_MAX) return false;
    for(size_t i=0;i<GENESIS_PAGED_SPACES;++i) if(!s->ids[i]) {
        s->ids[i]=++s->next_id;*out=(genesis_paged_id_t){s->epoch,s->next_id};return true;
    }
    return false;
}
bool genesis_paged_spaces_map(genesis_paged_spaces_t *s,genesis_paged_id_t id,uint64_t va,
    unsigned permissions,const uint8_t *initial,size_t count) {
    const size_t space=find_space(s,id);uint64_t dummy;genesis_x86_indices_t ix;
    if(space==GENESIS_PAGED_SPACES||va%PAGE||count>PAGE||(count&&!initial)||
        !genesis_x86_user_indices(va,&ix)||
        !genesis_x86_leaf_encode(s->trees[space].bits,s->arena.pool.base,permissions,&dummy)||
        find_record(s,id.id,va)!=GENESIS_LEASE_MAX) return false;
    size_t slot=0;while(slot<GENESIS_LEASE_MAX&&s->records[slot].id) ++slot;
    if(slot==GENESIS_LEASE_MAX) return false;
    genesis_page_lease_t lease;
    if(!genesis_page_arena_take(&s->arena,id.id,&lease)) return false;
    if((count&&!genesis_page_arena_write(&s->arena,id.id,lease,0,initial,count))||
        !genesis_paging_tree_map(&s->trees[space],va,lease.address,permissions)) {
        (void)genesis_page_arena_release(&s->arena,id.id,lease);return false;
    }
    s->records[slot]=(genesis_paged_record_t){id.id,va,lease};return true;
}
static const genesis_paged_record_t *resolve(const genesis_paged_spaces_t *s,genesis_paged_id_t id,
    uint64_t va,unsigned access,size_t count) {
    const size_t space=find_space(s,id);uint64_t pa;unsigned p;
    if(space==GENESIS_PAGED_SPACES||count>PAGE-va%PAGE||
        !genesis_paging_tree_translate(&s->trees[space],va,&pa,&p)||(p&access)!=access) return 0;
    const size_t n=find_record(s,id.id,va-va%PAGE);
    if(n==GENESIS_LEASE_MAX||s->records[n].lease.address!=pa-pa%PAGE) return 0;
    return &s->records[n];
}
bool genesis_paged_spaces_unmap(genesis_paged_spaces_t *s,genesis_paged_id_t id,uint64_t va) {
    if(va%PAGE) return false;
    const genesis_paged_record_t *r=resolve(s,id,va,0,1);
    if(!r) return false;
    const size_t n=(size_t)(r-s->records),space=find_space(s,id);
    if(!genesis_paging_tree_unmap(&s->trees[space],va)||
        !genesis_page_arena_release(&s->arena,id.id,r->lease)) return false;
    s->records[n].id=0;return true;
}
bool genesis_paged_spaces_destroy(genesis_paged_spaces_t *s,genesis_paged_id_t id) {
    const size_t space=find_space(s,id);
    if(space==GENESIS_PAGED_SPACES) return false;
    for(size_t i=0;i<GENESIS_LEASE_MAX;++i) if(s->records[i].id==id.id)
        if(!genesis_paged_spaces_unmap(s,id,s->records[i].va)) return false;
    if(genesis_paging_tree_tables(&s->trees[space])!=1) return false;
    s->ids[space]=0;return true;
}
bool genesis_paged_spaces_read(const genesis_paged_spaces_t *s,genesis_paged_id_t id,uint64_t va,uint8_t *out,size_t count) {
    const genesis_paged_record_t *r=resolve(s,id,va,GENESIS_X86_READ,count);
    return r&&genesis_page_arena_read(&s->arena,id.id,r->lease,(size_t)(va%PAGE),out,count);
}
bool genesis_paged_spaces_write(genesis_paged_spaces_t *s,genesis_paged_id_t id,uint64_t va,const uint8_t *in,size_t count) {
    const genesis_paged_record_t *r=resolve(s,id,va,GENESIS_X86_WRITE,count);
    return r&&genesis_page_arena_write(&s->arena,id.id,r->lease,(size_t)(va%PAGE),in,count);
}
