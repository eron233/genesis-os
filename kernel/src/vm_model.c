#include "vm_model.h"
#define USER_MIN UINT64_C(0x10000)
#define USER_END (UINT64_C(1)<<47)
#define ACCESS_MASK (GENESIS_VM_READ|GENESIS_VM_WRITE|GENESIS_VM_EXEC)
static bool valid_space(const genesis_vm_t *v, genesis_vm_space_t s) {
    if (!v || !s.id || !v->epoch || s.epoch!=v->epoch) return false;
    for (size_t i=0;i<GENESIS_VM_SPACES;++i) if (v->spaces[i]==s.id) return true;
    return false;
}
static bool page_address(uint64_t address) {
    return address>=USER_MIN && address<USER_END && !(address%GENESIS_PLAN_PAGE);
}
static size_t lookup(const genesis_vm_t *v, uint64_t id, uint64_t address) {
    for (size_t i=0;i<GENESIS_VM_MAPS;++i)
        if (v->mappings[i].space==id && v->mappings[i].address==address) return i;
    return GENESIS_VM_MAPS;
}
bool genesis_vm_init(genesis_vm_t *v, const genesis_memory_plan_t *plan, uint64_t epoch, uint8_t *bytes, size_t length) {
    if (!v || !genesis_page_arena_init(&v->arena,plan,epoch,bytes,length)) return false;
    v->epoch=epoch; v->next_id=0;
    for (size_t i=0;i<GENESIS_VM_SPACES;++i) v->spaces[i]=0;
    for (size_t i=0;i<GENESIS_VM_MAPS;++i) v->mappings[i].space=0;
    return true;
}
bool genesis_vm_create(genesis_vm_t *v, genesis_vm_space_t *out) {
    if (!v || !out || !v->epoch || v->next_id==UINT64_MAX) return false;
    for (size_t i=0;i<GENESIS_VM_SPACES;++i) if (!v->spaces[i]) {
        v->spaces[i]=++v->next_id;
        *out=(genesis_vm_space_t){v->epoch,v->next_id}; return true;
    }
    return false;
}
bool genesis_vm_destroy(genesis_vm_t *v, genesis_vm_space_t s) {
    if (!valid_space(v,s)) return false;
    /* Explicit unmap required: destroy never partially releases mappings. */
    for (size_t i=0;i<GENESIS_VM_MAPS;++i) if (v->mappings[i].space==s.id) return false;
    for (size_t i=0;i<GENESIS_VM_SPACES;++i) if (v->spaces[i]==s.id) {v->spaces[i]=0; return true;}
    return false;
}
bool genesis_vm_map(genesis_vm_t *v, genesis_vm_space_t s, uint64_t address, unsigned permissions, const uint8_t *initial, size_t count) {
    if (!valid_space(v,s) || !page_address(address) || !permissions || (permissions&~ACCESS_MASK) ||
        ((permissions&GENESIS_VM_WRITE)&&(permissions&GENESIS_VM_EXEC)) || count>GENESIS_PLAN_PAGE ||
        (count&&!initial) || lookup(v,s.id,address)!=GENESIS_VM_MAPS) return false;
    size_t slot=0;
    while (slot<GENESIS_VM_MAPS && v->mappings[slot].space) ++slot;
    if (slot==GENESIS_VM_MAPS) return false;
    genesis_page_lease_t lease;
    if (!genesis_page_arena_take(&v->arena,s.id,&lease)) return false;
    if (count && !genesis_page_arena_write(&v->arena,s.id,lease,0,initial,count)) {
        (void)genesis_page_arena_release(&v->arena,s.id,lease); return false;
    }
    v->mappings[slot]=(genesis_vm_mapping_t){s.id,address,permissions,lease};
    return true;
}
bool genesis_vm_unmap(genesis_vm_t *v, genesis_vm_space_t s, uint64_t address) {
    if (!valid_space(v,s) || !page_address(address)) return false;
    size_t slot=lookup(v,s.id,address);
    if (slot==GENESIS_VM_MAPS || !genesis_page_arena_release(&v->arena,s.id,v->mappings[slot].lease)) return false;
    v->mappings[slot].space=0; return true;
}
static const genesis_vm_mapping_t *resolve(const genesis_vm_t *v, genesis_vm_space_t s, uint64_t address, size_t count, unsigned access) {
    if (!valid_space(v,s) || address<USER_MIN || address>=USER_END || !access || (access&~ACCESS_MASK)) return 0;
    const size_t offset=(size_t)(address%GENESIS_PLAN_PAGE);
    if (count>GENESIS_PLAN_PAGE-offset) return 0;
    const size_t slot=lookup(v,s.id,address-offset);
    if (slot==GENESIS_VM_MAPS || (v->mappings[slot].permissions&access)!=access) return 0;
    return &v->mappings[slot];
}
bool genesis_vm_check(const genesis_vm_t *v, genesis_vm_space_t s, uint64_t address, unsigned access) {
    return resolve(v,s,address,1,access)!=0;
}
bool genesis_vm_read(const genesis_vm_t *v, genesis_vm_space_t s, uint64_t address, uint8_t *out, size_t count) {
    const genesis_vm_mapping_t *m=resolve(v,s,address,count,GENESIS_VM_READ);
    return m && genesis_page_arena_read(&v->arena,s.id,m->lease,(size_t)(address%GENESIS_PLAN_PAGE),out,count);
}
bool genesis_vm_write(genesis_vm_t *v, genesis_vm_space_t s, uint64_t address, const uint8_t *in, size_t count) {
    const genesis_vm_mapping_t *m=resolve(v,s,address,count,GENESIS_VM_WRITE);
    return m && genesis_page_arena_write(&v->arena,s.id,m->lease,(size_t)(address%GENESIS_PLAN_PAGE),in,count);
}
