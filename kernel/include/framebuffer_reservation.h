#ifndef GENESIS_FRAMEBUFFER_RESERVATION_H
#define GENESIS_FRAMEBUFFER_RESERVATION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Multiboot1 framebuffer metadata only; no video memory access. */
typedef struct { uint64_t begin, end, palette_begin, palette_end; } genesis_fb_reservation_t;
bool genesis_framebuffer_reservation(const uint8_t *info, size_t bytes, genesis_fb_reservation_t *out);
#endif
