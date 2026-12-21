#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "boot_reservations.h"
static void put(uint8_t *p, uint32_t v) {
    for (size_t i=0;i<4;++i) { p[i]=(uint8_t)v; v >>= 8; }
}
int main(void) {
    uint8_t data[8192]={0};
    const uint32_t base=0x200000;
    genesis_boot_snapshot_t s={data,sizeof(data),base};
    genesis_plan_range_t image={0x100000,0x110000};
    genesis_boot_reservations_t r;
    put(data,(1u<<6)|(1u<<2)|(1u<<9));
    put(data+44,24); put(data+48,base+256);
    put(data+16,base+512); put(data+64,base+1024);
    memcpy(data+512,"cmd",4); memcpy(data+1024,"GRUB",5);
    assert(genesis_boot_reservations(s,base,image,&r));
    assert(r.count==5 && r.ranges[1].end==base+116 && r.ranges[2].end==base+280);
    assert(r.ranges[3].end==base+516 && r.ranges[4].end==base+1029);
    const genesis_boot_reservations_t old=r;
    for (unsigned bit=0;bit<32;++bit) {
        if (((1u<<0)|(1u<<1)|(1u<<2)|(1u<<3)|(1u<<6)|(1u<<9)|(1u<<12)) & (1u<<bit)) continue;
        put(data,(1u<<6)|(1u<<bit));
        assert(!genesis_boot_reservations(s,base,image,&r));
    }
    put(data,1u<<6); put(data+48,base+20);
    assert(!genesis_boot_reservations(s,base,image,&r));
    put(data+48,base+256); put(data+44,8193);
    assert(!genesis_boot_reservations(s,base,image,&r));
    put(data+44,24); put(data,(1u<<6)|(1u<<2)); put(data+16,base+2048);
    memset(data+2048,'x',4096);
    assert(!genesis_boot_reservations(s,base,image,&r));
    put(data+16,base+8192);
    assert(!genesis_boot_reservations(s,base,image,&r));
    assert(r.count==old.count && !memcmp(r.ranges,old.ranges,sizeof(r.ranges)));
    put(data,1u<<6);
    assert(genesis_boot_reservations(s,base,image,&r) && r.count==3);
    assert(!genesis_boot_reservations(s,base,(genesis_plan_range_t){base,base+4096},&r));
    assert(!genesis_boot_reservations((genesis_boot_snapshot_t){data,115,base},base,image,&r));
    puts("Boot reservations: OK");
}
