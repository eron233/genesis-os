#include "boot_reservations.h"

#define LIMIT (UINT64_C(1) << 30)
#define INFO_BYTES 116u
#define SUPPORTED ((1u<<0)|(1u<<1)|(1u<<2)|(1u<<6)|(1u<<9))

static const uint8_t *view(genesis_boot_snapshot_t s, uint64_t at, size_t n) {
    if (!s.bytes || !at || at < s.base || at >= LIMIT || n > LIMIT-at) return 0;
    uint64_t offset = at-s.base;
    if (offset > s.length || n > s.length-(size_t)offset) return 0;
    return s.bytes+(size_t)offset;
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static bool append(genesis_boot_reservations_t *r, uint64_t begin, uint64_t end) {
    if (begin >= end || end > LIMIT || r->count == GENESIS_BOOT_RESERVATION_MAX) return false;
    for (size_t i=0; i<r->count; ++i)
        if (begin < r->ranges[i].end && r->ranges[i].begin < end) return false;
    r->ranges[r->count++] = (genesis_plan_range_t){begin,end};
    return true;
}
static bool string_range(genesis_boot_snapshot_t s, uint32_t at, genesis_boot_reservations_t *r) {
    for (size_t i=0; i<GENESIS_BOOT_STRING_MAX; ++i) {
        const uint8_t *p = view(s,(uint64_t)at+i,1);
        if (!p) return false;
        if (!*p) return append(r,at,(uint64_t)at+i+1);
    }
    return false;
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
    genesis_boot_reservations_t next = {0};
    if (!append(&next,image.begin,image.end) ||
        !append(&next,info,(uint64_t)info+INFO_BYTES) ||
        !append(&next,address,(uint64_t)address+length)) return false;
    if ((flags & (1u<<2)) && !string_range(s,le32(p+16),&next)) return false;
    if ((flags & (1u<<9)) && !string_range(s,le32(p+64),&next)) return false;
    *out = next;
    return true;
}
