#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paged_snapshot.h"
static genesis_paged_spaces_t vm;
static uint8_t backing[48*4096+2], image[GENESIS_PAGING_IMAGE_BYTES+2];
static const uint64_t base=0x100000;
static const uint64_t vas[]={0x10000,0x11000,0x200000};
static const unsigned perms[]={1,3,5};
/* Independent little-endian walker for the test's 48-bit fixtures. */
static uint64_t entry(size_t offset) {
    assert(offset<=GENESIS_PAGING_IMAGE_BYTES-8);
    uint64_t value=0;
    for(unsigned b=0;b<8;++b) value|=(uint64_t)image[1+offset+b]<<(8*b);
    return value;
}
static bool walk(uint64_t root,uint64_t va,uint64_t *pa,unsigned *p) {
    const uint64_t mask=UINT64_C(0x0000fffffffff000);
    uint64_t table=root;
    unsigned access=7;
    for(int shift=39;shift>=12;shift-=9) {
        assert(table>=base&&table-base<GENESIS_PAGING_IMAGE_BYTES&&!(table%4096));
        const uint64_t e=entry((size_t)(table-base)+8*((va>>shift)&511u));
        if(!(e&1)) return false;
        assert(e&4);
        if(!(e&2)) access&=~2u;
        if(e>>63) access&=~4u;
        table=e&mask;
        if(shift>12) assert(!(e&128));
    }
    *pa=table+(va%4096);*p=access;return true;
}
static void rejected(genesis_paged_id_t id,size_t length) {
    uint64_t root=123;
    memset(image,0xa5,sizeof(image));
    assert(!genesis_paged_snapshot(&vm,id,image+1,length,&root));
    assert(root==123);
    for(size_t n=0;n<sizeof(image);++n) assert(image[n]==0xa5);
}
int main(void) {
    const genesis_memory_plan_t plan={.base=base,.pages=48,.available=15,.bitmap={UINT64_C(0xfffe00000000)}};
    memset(backing,0xa5,sizeof(backing));
    assert(genesis_paged_spaces_init(&vm,&plan,48,base,7,backing+1,sizeof(backing)-2));
    for(size_t cycle=0;cycle<128;++cycle) {
        genesis_paged_id_t ids[GENESIS_PAGED_SPACES];
        for(size_t s=0;s<GENESIS_PAGED_SPACES;++s) {
            assert(genesis_paged_spaces_create(&vm,&ids[s]));
            for(size_t i=0;i<3;++i) {
                const uint8_t value=(uint8_t)(1+3*s+i);
                assert(genesis_paged_spaces_map(&vm,ids[s],vas[i],perms[i],&value,1));
            }
        }
        uint64_t seen=0;
        for(size_t s=0;s<GENESIS_PAGED_SPACES;++s) {
            uint64_t root,pa;unsigned p;uint8_t out;
            memset(image,0xa5,sizeof(image));
            assert(genesis_paged_snapshot(&vm,ids[s],image+1,GENESIS_PAGING_IMAGE_BYTES,&root));
            assert(root==base+s*4096&&image[0]==0xa5&&image[sizeof(image)-1]==0xa5);
            for(size_t other=0;other<GENESIS_PAGED_SPACES;++other) if(other!=s)
                for(size_t j=0;j<512;++j) assert(entry(other*4096+j*8)==0);
            for(size_t i=0;i<3;++i) {
                assert(walk(root,vas[i],&pa,&p)&&p==perms[i]);
                assert(pa>=base+33*4096&&pa<base+48*4096&&!(pa%4096));
                const uint64_t bit=UINT64_C(1)<<((pa-base)/4096);
                assert(!(seen&bit));seen|=bit;
                assert(backing[1+pa-base]==1+3*s+i);
                assert(genesis_paged_spaces_read(&vm,ids[s],vas[i],&out,1)&&out==backing[1+pa-base]);
                uint64_t end;unsigned endp;
                assert(walk(root,vas[i]+4095,&end,&endp)&&end==pa+4095&&endp==p);
            }
            assert(!walk(root,0x12000,&pa,&p));
            assert(genesis_paged_spaces_unmap(&vm,ids[s],vas[1]));
            assert(genesis_paged_snapshot(&vm,ids[s],image+1,GENESIS_PAGING_IMAGE_BYTES,&root));
            assert(!walk(root,vas[1],&pa,&p));
            assert(walk(root,vas[0],&pa,&p)&&p==perms[0]);
            assert(walk(root,vas[2],&pa,&p)&&p==perms[2]);
        }
        rejected((genesis_paged_id_t){8,ids[0].id},GENESIS_PAGING_IMAGE_BYTES);
        rejected(ids[0],GENESIS_PAGING_IMAGE_BYTES-1);
        for(size_t s=0;s<GENESIS_PAGED_SPACES;++s) assert(genesis_paged_spaces_destroy(&vm,ids[s]));
        rejected(ids[0],GENESIS_PAGING_IMAGE_BYTES);
        assert(vm.arena.pool.live==0&&vm.arena.pool.free_pages==15&&genesis_paging_pool_used(&vm.tables)==0);
    }
    for(size_t n=0;n<48*4096;++n) assert(backing[1+n]==(n/4096<33?0xa5:0));
    assert(backing[0]==0xa5&&backing[sizeof(backing)-1]==0xa5);
    puts("Paged snapshot: 128 four-space cycles, 1024 exports OK");
}
