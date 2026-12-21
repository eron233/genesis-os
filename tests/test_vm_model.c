#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "vm_model.h"
static genesis_vm_t vm;
static uint8_t bytes[4*4096];
int main(void) {
    const genesis_memory_plan_t plan={.base=0x1000,.pages=4,.available=3,.bitmap={13}};
    const uint64_t va=0x10000;
    const uint8_t a=7,b=9;
    uint8_t out=0;
    genesis_vm_space_t x,y,z;
    memset(bytes,0xa5,sizeof(bytes));
    assert(genesis_vm_init(&vm,&plan,1,bytes,sizeof(bytes)));
    assert(genesis_vm_create(&vm,&x) && genesis_vm_create(&vm,&y));
    assert(!genesis_vm_map(&vm,x,va,GENESIS_VM_WRITE|GENESIS_VM_EXEC,0,0));
    assert(!genesis_vm_map(&vm,x,va+1,GENESIS_VM_READ,0,0));
    assert(!genesis_vm_map(&vm,x,0,GENESIS_VM_READ,0,0));
    assert(!genesis_vm_map(&vm,x,UINT64_C(1)<<47,GENESIS_VM_READ,0,0));
    assert(genesis_vm_map(&vm,x,va,GENESIS_VM_READ|GENESIS_VM_WRITE,&a,1));
    assert(genesis_vm_map(&vm,y,va,GENESIS_VM_READ,&b,1));
    assert(!genesis_vm_map(&vm,x,va,GENESIS_VM_READ,0,0));
    assert(genesis_vm_read(&vm,x,va,&out,1) && out==a);
    assert(genesis_vm_read(&vm,y,va,&out,1) && out==b);
    assert(genesis_vm_write(&vm,x,va,&b,1));
    assert(!genesis_vm_write(&vm,y,va,&a,1));
    assert(!genesis_vm_read(&vm,x,va+4095,&out,2));
    assert(!genesis_vm_read(&vm,x,va,&out,SIZE_MAX));
    assert(!genesis_vm_check(&vm,x,va,GENESIS_VM_EXEC));
    assert(genesis_vm_map(&vm,x,va+4096,GENESIS_VM_READ|GENESIS_VM_EXEC,&a,1));
    assert(genesis_vm_check(&vm,x,va+4096,GENESIS_VM_EXEC));
    assert(!genesis_vm_write(&vm,x,va+4096,&b,1));
    assert(!genesis_vm_map(&vm,y,va+4096,GENESIS_VM_READ,0,0));
    assert(!genesis_vm_destroy(&vm,x));
    assert(genesis_vm_unmap(&vm,x,va));
    assert(!genesis_vm_read(&vm,x,va,&out,1));
    assert(!genesis_vm_unmap(&vm,x,va));
    assert(genesis_vm_map(&vm,y,va+4096,GENESIS_VM_READ,0,0));
    assert(genesis_vm_read(&vm,y,va+4096,&out,1) && out==0);
    assert(genesis_vm_unmap(&vm,x,va+4096));
    assert(genesis_vm_destroy(&vm,x));
    assert(genesis_vm_create(&vm,&z) && z.id!=x.id);
    assert(!genesis_vm_map(&vm,x,va,GENESIS_VM_READ,0,0));
    assert(!genesis_vm_check(&vm,(genesis_vm_space_t){2,y.id},va,GENESIS_VM_READ));
    assert(genesis_vm_unmap(&vm,y,va) && genesis_vm_unmap(&vm,y,va+4096));
    assert(genesis_vm_destroy(&vm,y) && genesis_vm_destroy(&vm,z));
    for(size_t i=0;i<sizeof(bytes);++i) assert(bytes[i]==(i/4096==1?0xa5:0));
    assert(vm.arena.pool.live==0 && vm.arena.pool.free_pages==3);
    puts("Virtual memory model: OK");
}
