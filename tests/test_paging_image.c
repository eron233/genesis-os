#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paging_image.h"
static genesis_paging_pool_t pool;
static uint8_t output[GENESIS_PAGING_IMAGE_BYTES+2];
static uint64_t root;
static uint64_t get(size_t n,size_t j) {
    uint64_t v=0;
    for(size_t b=0;b<8;++b) v|=(uint64_t)output[1+n*4096+j*8+b]<<(8*b);
    return v;
}
static void fixture(void) {
    memset(&pool,0,sizeof(pool));pool.base=0x100000;pool.bits=48;
    const size_t slots[]={1,4,5,6};
    for(size_t i=0;i<4;++i) {pool.level[slots[i]]=4-i;pool.owner[slots[i]]=2;}
    for(size_t i=0;i<3;++i) assert(genesis_x86_table_link(48,pool.base+slots[i+1]*4096,&pool.entries[slots[i]][0]));
    assert(genesis_x86_leaf_encode(48,0x200000,3,&pool.entries[6][16]));
    pool.level[0]=4;pool.owner[0]=1;pool.entries[0][0]=0xdeadbeef;
}
static void rejected(void) {
    memset(output,0xa5,sizeof(output));root=123;
    assert(!genesis_paging_image_export(&pool,1,output+1,GENESIS_PAGING_IMAGE_BYTES,&root));
    assert(root==123);
    for(size_t i=0;i<sizeof(output);++i) assert(output[i]==0xa5);
}
int main(void) {
    fixture();memset(output,0xa5,sizeof(output));
    assert(genesis_paging_image_export(&pool,1,output+1,GENESIS_PAGING_IMAGE_BYTES,&root));
    assert(root==0x101000&&output[0]==0xa5&&output[sizeof(output)-1]==0xa5);
    for(size_t n=0;n<GENESIS_POOL_TABLES;++n) for(size_t j=0;j<512;++j)
        assert(get(n,j)==(pool.owner[n]==2?pool.entries[n][j]:0));
    assert(get(6,16)==UINT64_C(0x8000000000200007));
    assert(!genesis_paging_image_export(&pool,1,output+1,GENESIS_PAGING_IMAGE_BYTES-1,&root));
    fixture();pool.owner[5]=1;rejected();
    fixture();pool.level[5]=3;rejected();
    fixture();pool.entries[1][1]=pool.entries[1][0];rejected();
    fixture();pool.entries[1][256]=pool.entries[1][0];rejected();
    fixture();pool.owner[7]=2;pool.level[7]=1;rejected();
    fixture();pool.entries[6][0]=pool.entries[6][16];rejected();
    fixture();pool.entries[6][16]=0x200007;rejected();
    fixture();assert(genesis_x86_leaf_encode(48,pool.base,1,&pool.entries[6][16]));rejected();
    fixture();pool.entries[4][0]|=128;rejected();
    fixture();pool.entries[5][0]=0x90000007;rejected();
    fixture();pool.bits=53;rejected();
    puts("Paging image: export and 11 rejection scenarios OK");
}
