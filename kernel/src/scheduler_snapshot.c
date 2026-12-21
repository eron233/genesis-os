#include "scheduler_snapshot.h"

static void put_le(uint8_t *out, uint64_t value, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        out[i] = (uint8_t)value;
        value >>= 8;
    }
}

size_t genesis_scheduler_snapshot(const genesis_scheduler_t *s, uint64_t sequence,
                                  uint8_t *out, size_t capacity) {
    if (!s || !out || !sequence || s->count > GENESIS_MAX_TASKS) return 0;
    if ((!s->count && s->cursor) || (s->count && s->cursor >= s->count)) return 0;
    const size_t length = GENESIS_SNAPSHOT_HEADER + 8u * s->count;
    if (capacity < length) return 0;
    for (size_t i = 0; i < s->count; ++i) {
        if (!s->tasks[i]) return 0;
        for (size_t j = 0; j < i; ++j)
            if (s->tasks[i] == s->tasks[j]) return 0;
    }
    out[0] = 'G'; out[1] = 'S'; out[2] = 'D'; out[3] = '1';
    put_le(out + 4, s->count, 2);
    put_le(out + 6, s->cursor, 2);
    put_le(out + 8, sequence, 8);
    for (size_t i = 0; i < s->count; ++i)
        put_le(out + GENESIS_SNAPSHOT_HEADER + 8u * i, s->tasks[i], 8);
    return length;
}
