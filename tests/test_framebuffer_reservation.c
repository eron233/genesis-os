#include <assert.h>
#include <stdio.h>
#include "framebuffer_reservation.h"
static void put(uint8_t *p, uint64_t v, size_t n) {
    for (size_t i=0;i<n;++i) {p[i]=(uint8_t)v;v>>=8;}
}
int main(void) {
    uint8_t info[116]={0};
    genesis_fb_reservation_t r;
    put(info,1u<<12,4);put(info+88,UINT64_C(0x100000000),8);
    put(info+96,4096,4);put(info+100,800,4);put(info+104,600,4);
    info[108]=32;info[109]=1;
    info[110]=16;info[111]=8;info[112]=8;info[113]=8;info[114]=0;info[115]=8;
    assert(genesis_framebuffer_reservation(info,sizeof(info),&r));
    assert(r.begin==UINT64_C(0x100000000) && r.end-r.begin==4096u*600u && !r.palette_begin);
    info[112]=16;
    assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    info[112]=8;put(info+96,3199,4);
    assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    put(info+96,4096,4);put(info+88,UINT64_MAX-1,8);
    assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    assert(r.begin==UINT64_C(0x100000000));
    put(info+88,0xb8000,8);put(info+96,160,4);put(info+100,80,4);put(info+104,25,4);
    info[108]=16;info[109]=2;
    assert(genesis_framebuffer_reservation(info,sizeof(info),&r) && r.end==0xb8000+4000);
    info[108]=8;assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    info[109]=0;put(info+110,0x200000,4);put(info+114,256,2);
    assert(genesis_framebuffer_reservation(info,sizeof(info),&r) && r.palette_end==0x200300);
    put(info+114,257,2);assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    put(info+114,256,2);put(info+110,0xb8000,4);
    assert(!genesis_framebuffer_reservation(info,sizeof(info),&r));
    assert(!genesis_framebuffer_reservation(info,115,&r));
    puts("Framebuffer reservations: OK");
}
