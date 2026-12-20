#include "boot_reservations.h"
#include "memory_inventory.h"
#include "framebuffer_reservation.h"

#define LIMIT (UINT64_C(1) << 30)
#define INFO_BYTES 116u
#define SUPPORTED ((1u<<0)|(1u<<1)|(1u<<2)|(1u<<3)|(1u<<6)|(1u<<9)|(1u<<12))

static const uint8_t *view(genesis_boot_snapshot_t s, uint64_t at, size_t n) {
    if (!s.bytes || !at || at < s.base || at >= LIMIT || n > LIMIT-at) return 0;
    uint64_t offset = at-s.base;
    if (offset > s.length || n > s.length-(size_t)offset) return 0;
    return s.bytes+(size_t)offset;
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static bool append_range(genesis_boot_reservations_t *r, uint64_t begin, uint64_t end) {
    if (begin >= end || r->count == GENESIS_BOOT_RESERVATION_MAX) return false;
    for (size_t i=0; i<r->count; ++i)
        if (begin < r->ranges[i].end && r->ranges[i].begin < end) return false;
    r->ranges[r->count++] = (genesis_plan_range_t){begin,end};
    return true;
}
static bool append(genesis_boot_reservations_t *r, uint64_t begin, uint64_t end) {
    return end <= LIMIT && append_range(r,begin,end);
}
static bool string_range(genesis_boot_snapshot_t s, uint32_t at, genesis_boot_reservations_t *r) {
    for (size_t i=0; i<GENESIS_BOOT_STRING_MAX; ++i) {
        const uint8_t *p = view(s,(uint64_t)at+i,1);
        if (!p) return false;
        if (!*p) return append(r,at,(uint64_t)at+i+1);
    }
    return false;
}
static bool modules(genesis_boot_snapshot_t s, const uint8_t *p, genesis_boot_reservations_t *r) {
    const uint32_t count=le32(p+20), at=le32(p+24);
    if (count > GENESIS_BOOT_MODULE_MAX) return false;
    if (!count) return true;
    const size_t bytes=(size_t)count*16u;
    const uint8_t *table=view(s,at,bytes);
    if (!table || !append(r,at,(uint64_t)at+bytes)) return false;
    for (size_t i=0;i<count;++i) {
        const uint8_t *m=table+16u*i;
        const uint32_t begin=le32(m), end=le32(m+4), name=le32(m+8);
        /* Payload is reserved by address; bytes are not read. */
        if (!begin || !append(r,begin,end) || (name && !string_range(s,name,r))) return false;
    }
    return true;
}
bool genesis_boot_reservations(genesis_boot_snapshot_t s, uint32_t info,
    genesis_plan_range_t image, genesis_boot_reservations_t *out) {
    if (!out || !image.begin || image.begin % GENESIS_PLAN_PAGE || image.end % GENESIS_PLAN_PAGE ||
        !s.bytes || s.base >= LIMIT || s.length > LIMIT-s.base) return false;
    const uint8_t *p = view(s,info,INFO_BYTES);
    if (!p) return false;
    const uint32_t flags = le32(p);
    if ((flags & ~SUPPORTED) || !(flags & (1u<<6))) return false;
    const uint32_t length = le32(p+44), address = le32(p+48);
    if (!length || length > 8192u || !view(s,address,length)) return false;
    genesis_boot_reservations_t next;
    next.count = 0;
    if (!append(&next,image.begin,image.end) ||
        !append(&next,info,(uint64_t)info+INFO_BYTES) ||
        !append(&next,address,(uint64_t)address+length)) return false;
    if ((flags & (1u<<2)) && !string_range(s,le32(p+16),&next)) return false;
    if ((flags & (1u<<9)) && !string_range(s,le32(p+64),&next)) return false;
    if ((flags & (1u<<3)) && !modules(s,p,&next)) return false;
    if (flags & (1u<<12)) {
        genesis_fb_reservation_t fb;
        if (!genesis_framebuffer_reservation(p,INFO_BYTES,&fb) ||
            !append_range(&next,fb.begin,fb.end)) return false;
        if (fb.palette_begin &&
            (!view(s,fb.palette_begin,(size_t)(fb.palette_end-fb.palette_begin)) ||
             !append(&next,fb.palette_begin,fb.palette_end))) return false;
    }
    for (size_t i=0;i<next.count;++i) out->ranges[i]=next.ranges[i];
    for (size_t i=next.count;i<GENESIS_BOOT_RESERVATION_MAX;++i)
        out->ranges[i]=(genesis_plan_range_t){0,0};
    out->count=next.count;
    return true;
}
bool genesis_boot_memory_plan(genesis_boot_snapshot_t s, uint32_t info,
    genesis_plan_range_t image, genesis_plan_range_t window,
    const genesis_plan_range_t *extra, size_t extra_count, genesis_memory_plan_t *out) {
    if (!out || window.end > LIMIT || extra_count >= GENESIS_PLAN_MAX_RANGES || (extra_count && !extra)) return false;
    genesis_boot_reservations_t r;
    if (!genesis_boot_reservations(s,info,image,&r) ||
        extra_count >= GENESIS_PLAN_MAX_RANGES-r.count) return false;
    genesis_plan_range_t occupied[GENESIS_PLAN_MAX_RANGES];
    for (size_t i=0;i<r.count;++i) occupied[i]=r.ranges[i];
    for (size_t i=0;i<extra_count;++i) occupied[r.count+i]=extra[i];
    const uint8_t *p=view(s,info,INFO_BYTES);
    const uint32_t length=le32(p+44), address=le32(p+48);
    return genesis_memory_inventory(out,view(s,address,length),length,window,occupied,r.count+extra_count);
}
