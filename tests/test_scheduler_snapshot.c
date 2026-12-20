#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "scheduler_snapshot.h"

int main(void) {
    genesis_scheduler_t s;
    uint8_t out[GENESIS_SNAPSHOT_MAX + 1];
    genesis_scheduler_init(&s);
    memset(out, 0xa5, sizeof(out));
    assert(genesis_scheduler_snapshot(&s, 1, out, sizeof(out)) == 16);
    assert(!memcmp(out, "GSD1", 4) && out[4] == 0 && out[8] == 1 && out[16] == 0xa5);
    assert(genesis_scheduler_add(&s, 7));
    assert(genesis_scheduler_add(&s, 258));
    assert(genesis_scheduler_next(&s) == 7);
    const uint8_t fixture[] = {
        'G','S','D','1',2,0,1,0,42,0,0,0,0,0,0,0,
        7,0,0,0,0,0,0,0,2,1,0,0,0,0,0,0
    };
    assert(genesis_scheduler_snapshot(&s, 42, out, sizeof(out)) == sizeof(fixture));
    assert(!memcmp(out, fixture, sizeof(fixture)) && out[32] == 0xa5);
    memset(out, 0xa5, sizeof(out));
    assert(!genesis_scheduler_snapshot(&s, 42, out, 31));
    assert(!genesis_scheduler_snapshot(&s, 0, out, sizeof(out)));
    s.tasks[1] = 7;
    assert(!genesis_scheduler_snapshot(&s, 42, out, sizeof(out)));
    s.tasks[1] = 0;
    assert(!genesis_scheduler_snapshot(&s, 42, out, sizeof(out)));
    s.tasks[1] = 258;
    s.cursor = 2;
    assert(!genesis_scheduler_snapshot(&s, 42, out, sizeof(out)));
    s.count = GENESIS_MAX_TASKS + 1;
    assert(!genesis_scheduler_snapshot(&s, 42, out, sizeof(out)));
    for (size_t i = 0; i < sizeof(out); ++i) assert(out[i] == 0xa5);
    genesis_scheduler_init(&s);
    for (uint64_t i = 1; i <= GENESIS_MAX_TASKS; ++i) assert(genesis_scheduler_add(&s, i));
    assert(genesis_scheduler_snapshot(&s, UINT64_MAX, out, sizeof(out)) == GENESIS_SNAPSHOT_MAX);
    assert(out[4] == 64 && out[15] == 255 && out[GENESIS_SNAPSHOT_MAX] == 0xa5);
    puts("Scheduler snapshot: OK");
    return 0;
}
