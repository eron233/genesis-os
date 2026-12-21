#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "paging_tree.h"
static genesis_paging_tree_t tree, before;
int main(void) {
    uint64_t pa=0;unsigned p=0;
    assert(!genesis_paging_tree_init(&tree,32,0xffff0000));
    assert(genesis_paging_tree_init(&tree,48,0x100000));
    assert(genesis_paging_tree_tables(&tree)==1);
    assert(genesis_paging_tree_map(&tree,0x10000,0x200000,3));
    assert(genesis_paging_tree_map(&tree,0x11000,0x201000,5));
    assert(genesis_paging_tree_tables(&tree)==4);
    assert(genesis_paging_tree_translate(&tree,0x10fff,&pa,&p)&&pa==0x200fff&&p==3);
    assert(genesis_paging_tree_translate(&tree,0x11000,&pa,&p)&&pa==0x201000&&p==5);
    before=tree;
    assert(!genesis_paging_tree_map(&tree,0x10000,0x202000,1));
    assert(!genesis_paging_tree_map(&tree,0x12000,0x200000,1));
    assert(!genesis_paging_tree_map(&tree,0x12000,0x100000,1));
    assert(!genesis_paging_tree_map(&tree,0x12000,0x202000,7));
    assert(!genesis_paging_tree_map(&tree,0x12001,0x202000,1));
    assert(!genesis_paging_tree_unmap(&tree,0x12000));
    assert(!memcmp(&tree,&before,sizeof(tree)));
    assert(genesis_paging_tree_unmap(&tree,0x10000));
    assert(genesis_paging_tree_tables(&tree)==4);
    assert(!genesis_paging_tree_translate(&tree,0x10000,&pa,&p)&&pa==0x201000&&p==5);
    assert(genesis_paging_tree_unmap(&tree,0x11000));
    assert(genesis_paging_tree_tables(&tree)==1);
    for(size_t i=0;i<10;++i) assert(genesis_paging_tree_map(&tree,((uint64_t)i<<39)+0x10000,0x200000+i*4096,1));
    assert(genesis_paging_tree_tables(&tree)==31);
    before=tree;
    assert(!genesis_paging_tree_map(&tree,(UINT64_C(10)<<39)+0x10000,0x300000,1));
    assert(!memcmp(&tree,&before,sizeof(tree)));
    for(size_t i=0;i<10;++i) assert(genesis_paging_tree_unmap(&tree,((uint64_t)i<<39)+0x10000));
    assert(genesis_paging_tree_tables(&tree)==1);
    for(size_t i=0;i<1000;++i) {
        const uint64_t va=((uint64_t)(i%256)<<39)+0x10000+(i%512)*4096;
        assert(genesis_paging_tree_map(&tree,va,0x400000,3));
        assert(genesis_paging_tree_translate(&tree,va+123,&pa,&p)&&pa==0x40007b&&p==3);
        assert(genesis_paging_tree_unmap(&tree,va));
        assert(genesis_paging_tree_tables(&tree)==1);
    }
    puts("Paging tree: 1000 map/translate/unmap cycles OK");
}
