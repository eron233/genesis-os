// Verifica o prototipo no convidado usando exclusivamente memoria da propria imagem.
#include "frame_pool.h"

enum { BOOT_TEST_PAGES = 4 };
_Alignas(GENESIS_FRAME_SIZE)
static volatile uint8_t boot_test_pages[BOOT_TEST_PAGES][GENESIS_FRAME_SIZE];

bool genesis_frame_pool_boot_selfcheck(void) {
    genesis_frame_pool_t pool;
    const uint64_t base = (uintptr_t)&boot_test_pages[0][0];
    if (!genesis_frame_pool_init(&pool, base, BOOT_TEST_PAGES)) return false;

    uint64_t addresses[BOOT_TEST_PAGES];
    for (size_t i = 0; i < BOOT_TEST_PAGES; ++i) {
        if (!genesis_frame_pool_take(&pool, &addresses[i]) ||
            addresses[i] != base + i * GENESIS_FRAME_SIZE) return false;
        volatile uint8_t *page = (volatile uint8_t *)(uintptr_t)addresses[i];
        page[0] = (uint8_t)(0x31u + i);
        page[GENESIS_FRAME_SIZE - 1u] = (uint8_t)(0xB2u + i);
    }
    uint64_t recycled;
    if (genesis_frame_pool_take(&pool, &recycled)) return false;

    for (size_t i = 0; i < BOOT_TEST_PAGES; ++i) {
        volatile uint8_t *page = (volatile uint8_t *)(uintptr_t)addresses[i];
        if (page[0] != (uint8_t)(0x31u + i) ||
            page[GENESIS_FRAME_SIZE - 1u] != (uint8_t)(0xB2u + i)) return false;
        page[0] = 0u;
        page[GENESIS_FRAME_SIZE - 1u] = 0u;
    }

    return genesis_frame_pool_release(&pool, addresses[1]) &&
           !genesis_frame_pool_release(&pool, addresses[1]) &&
           genesis_frame_pool_take(&pool, &recycled) && recycled == addresses[1] &&
           !genesis_frame_pool_take(&pool, &recycled);
}
