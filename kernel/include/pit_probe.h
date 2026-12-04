#ifndef GENESIS_PIT_PROBE_H
#define GENESIS_PIT_PROBE_H

#include <stdint.h>

#define GENESIS_PIC_IRQ0_VECTOR  0x20u
#define GENESIS_PIC_IRQ7_VECTOR  0x27u
#define GENESIS_PIC_IRQ15_VECTOR 0x2fu

/* Emulator-only, single CPU, entered with IF cleared. Returns with IF cleared
 * and both legacy PICs masked. This is not a scheduler clock. */
uint64_t genesis_pit_probe(void);
void genesis_pit_irq0(void);
void genesis_pic_irq7(void);
void genesis_pic_irq15(void);

#endif
