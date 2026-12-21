#include "paging_codec.h"
#define PAGE_MASK UINT64_C(0xfff)
#define PRESENT UINT64_C(1)
#define WRITABLE UINT64_C(2)
#define USER UINT64_C(4)
#define ACCESSED UINT64_C(0x20)
#define DIRTY UINT64_C(0x40)
#define NX (UINT64_C(1)<<63)

static bool address_mask(unsigned bits, uint64_t *mask) {
    if (bits<32 || bits>52) return false;
    *mask=((UINT64_C(1)<<bits)-1)&~PAGE_MASK;
    return true;
}
static bool valid_permissions(unsigned p) {
    return (p&GENESIS_X86_READ) && !(p&~7u) &&
        !((p&GENESIS_X86_WRITE)&&(p&GENESIS_X86_EXEC));
}
bool genesis_x86_user_indices(uint64_t va, genesis_x86_indices_t *out) {
    if (!out || va<UINT64_C(0x10000) || va>=(UINT64_C(1)<<47)) return false;
    *out=(genesis_x86_indices_t){(va>>39)&511u,(va>>30)&511u,(va>>21)&511u,(va>>12)&511u,va&PAGE_MASK};
    return true;
}
bool genesis_x86_leaf_encode(unsigned bits, uint64_t physical, unsigned p, uint64_t *out) {
    uint64_t mask;
    if (!out || !address_mask(bits,&mask) || !physical || (physical&~mask) || !valid_permissions(p)) return false;
    *out=physical|PRESENT|USER|((p&GENESIS_X86_WRITE)?WRITABLE:0)|((p&GENESIS_X86_EXEC)?0:NX);
    return true;
}
bool genesis_x86_leaf_decode(unsigned bits, uint64_t entry, uint64_t *physical, unsigned *p) {
    uint64_t mask;
    if (!physical || !p || !address_mask(bits,&mask) || !(entry&mask) ||
        (entry&(PRESENT|USER))!=(PRESENT|USER) ||
        (entry&~(mask|PRESENT|WRITABLE|USER|ACCESSED|DIRTY|NX))) return false;
    const unsigned perms=GENESIS_X86_READ|((entry&WRITABLE)?GENESIS_X86_WRITE:0)|((entry&NX)?0:GENESIS_X86_EXEC);
    if (!valid_permissions(perms)) return false;
    *physical=entry&mask; *p=perms;
    return true;
}
bool genesis_x86_table_link(unsigned bits, uint64_t physical, uint64_t *out) {
    uint64_t mask;
    if (!out || !address_mask(bits,&mask) || !physical || (physical&~mask)) return false;
    /* Leaf permissions restrict this permissive user subtree. PS stays zero. */
    *out=physical|PRESENT|WRITABLE|USER;
    return true;
}
