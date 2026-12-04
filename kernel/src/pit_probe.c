#include "pit_probe.h"

enum {
    PIC_MASTER_CMD = 0x20, PIC_MASTER_DATA = 0x21,
    PIC_SLAVE_CMD = 0xa0, PIC_SLAVE_DATA = 0xa1,
    PIC_EOI = 0x20, PIC_READ_ISR = 0x0b,
    PIT_CHANNEL0 = 0x40, PIT_CONTROL = 0x43,
    PIT_MODE2_LO_HI = 0x34, PIT_DIVISOR = 11932,
    PROBE_TICKS = 5,
};

static volatile uint64_t ticks;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %w1" : : "a"(value), "Nd"(port) : "memory");
}
static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %w1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}

static void mask_both_pics(void) {
    outb(PIC_MASTER_DATA, 0xff);
    outb(PIC_SLAVE_DATA, 0xff);
}

void genesis_pit_irq0(void) {
    ++ticks;
    outb(PIC_MASTER_CMD, PIC_EOI);
}

void genesis_pic_irq7(void) {
    outb(PIC_MASTER_CMD, PIC_READ_ISR);
    if (inb(PIC_MASTER_CMD) & 0x80u)
        outb(PIC_MASTER_CMD, PIC_EOI);
}

void genesis_pic_irq15(void) {
    outb(PIC_SLAVE_CMD, PIC_READ_ISR);
    if (inb(PIC_SLAVE_CMD) & 0x80u)
        outb(PIC_SLAVE_CMD, PIC_EOI);
    outb(PIC_MASTER_CMD, PIC_EOI);
}

uint64_t genesis_pit_probe(void) {
    mask_both_pics();
    /* Cascaded, edge-triggered, with 8086 vector bases and manual EOI. */
    outb(PIC_MASTER_CMD, 0x11);
    outb(PIC_SLAVE_CMD, 0x11);
    outb(PIC_MASTER_DATA, GENESIS_PIC_IRQ0_VECTOR);
    outb(PIC_SLAVE_DATA, GENESIS_PIC_IRQ15_VECTOR & 0xf8u);
    outb(PIC_MASTER_DATA, 0x04);
    outb(PIC_SLAVE_DATA, 0x02);
    outb(PIC_MASTER_DATA, 0x01);
    outb(PIC_SLAVE_DATA, 0x01);
    mask_both_pics();

    ticks = 0;
    outb(PIT_CONTROL, PIT_MODE2_LO_HI);
    outb(PIT_CHANNEL0, PIT_DIVISOR & 0xffu);
    outb(PIT_CHANNEL0, PIT_DIVISOR >> 8);
    outb(PIC_MASTER_DATA, 0xfe); /* Only IRQ0. Slave remains masked. */

    /* The STI interrupt shadow makes the adjacent HLT atomic with enabling.
     * CLI protects the next counter read. A host-side timeout bounds failure. */
    while (ticks < PROBE_TICKS)
        __asm__ volatile ("sti; hlt; cli" : : : "memory");

    mask_both_pics();
    return ticks;
}
