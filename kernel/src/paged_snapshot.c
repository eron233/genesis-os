#include "paged_snapshot.h"
bool genesis_paged_snapshot(const genesis_paged_spaces_t *s,genesis_paged_id_t id,
    uint8_t *bytes,size_t length,uint64_t *root_address) {
    if(!s||!id.id||!id.epoch||id.epoch!=s->epoch) return false;
    for(size_t i=0;i<GENESIS_PAGED_SPACES;++i)
        if(s->ids[i]==id.id) return genesis_paging_image_export(&s->tables,i,bytes,length,root_address);
    return false;
}
