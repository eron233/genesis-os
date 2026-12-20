#include "framebuffer_reservation.h"

static uint64_t le(const uint8_t *p, size_t n) {
    uint64_t value=0;
    for (size_t i=0;i<n;++i) value |= (uint64_t)p[i] << (8u*i);
    return value;
}

bool genesis_framebuffer_reservation(const uint8_t *info, size_t bytes, genesis_fb_reservation_t *out) {
    if (!info || !out || bytes < 116u || !(le(info,4)&(1u<<12))) return false;
    const uint64_t addr=le(info+88,8), pitch=le(info+96,4), width=le(info+100,4), height=le(info+104,4);
    const unsigned bpp=info[108], type=info[109];
    if (!addr || !pitch || !width || !height || !bpp || bpp>32 || type>2) return false;
    if (type==2 && bpp!=16) return false;
    if (type==0 && bpp>8) return false;
    if ((width*bpp+7u)/8u > pitch) return false;
    const uint64_t length=pitch*height; /* both operands are u32 on the wire */
    if (length>UINT64_MAX-addr) return false;
    uint64_t palette=0, palette_end=0;
    if (type==0) {
        palette=le(info+110,4);
        const uint64_t colors=le(info+114,2);
        if (!palette || !colors || colors>(UINT64_C(1)<<bpp)) return false;
        palette_end=palette+3u*colors;
        if (addr<palette_end && palette<addr+length) return false;
    } else if (type==1) {
        uint64_t used=0;
        for (size_t i=110;i<116;i+=2) {
            const unsigned shift=info[i], count=info[i+1];
            if (!count || shift>=bpp || count>bpp-shift) return false;
            const uint64_t mask=((UINT64_C(1)<<count)-1u)<<shift;
            if (used&mask) return false;
            used|=mask;
        }
    }
    out->begin=addr; out->end=addr+length;
    out->palette_begin=palette; out->palette_end=palette_end;
    return true;
}
