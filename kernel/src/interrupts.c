#include <stdint.h>
#include "idt.h"
#include "serial.h"

#ifdef GENESIS_PIT_PROBE
#include "pit_probe.h"
#endif

#define GENESIS_EXCEPTION_COUNT 32u
#define GENESIS_KERNEL_CS 0x08u
#define GENESIS_INTERRUPT_GATE 0x8Eu

struct __attribute__((packed)) descriptor_table_ptr {
    uint16_t limit;
    uint64_t base;
};
extern void (*const genesis_exception_stubs[GENESIS_EXCEPTION_COUNT])(void);
#ifdef GENESIS_PIT_PROBE
extern void genesis_isr_32(void);
extern void genesis_isr_39(void);
extern void genesis_isr_47(void);
#define GENESIS_IDT_COUNT (GENESIS_PIC_IRQ15_VECTOR + 1u)
#else
#define GENESIS_IDT_COUNT GENESIS_EXCEPTION_COUNT
#endif
static genesis_idt_gate_t idt[GENESIS_IDT_COUNT] __attribute__((aligned(16)));
static volatile uint64_t breakpoints;

void genesis_interrupts_init(void) {
    for (unsigned i = 0; i < GENESIS_EXCEPTION_COUNT; ++i)
        genesis_idt_make_gate(&idt[i], (uintptr_t)genesis_exception_stubs[i],
                              GENESIS_KERNEL_CS, GENESIS_INTERRUPT_GATE);
#ifdef GENESIS_PIT_PROBE
    genesis_idt_make_gate(&idt[GENESIS_PIC_IRQ0_VECTOR], (uintptr_t)genesis_isr_32,
                          GENESIS_KERNEL_CS, GENESIS_INTERRUPT_GATE);
    genesis_idt_make_gate(&idt[GENESIS_PIC_IRQ7_VECTOR], (uintptr_t)genesis_isr_39,
                          GENESIS_KERNEL_CS, GENESIS_INTERRUPT_GATE);
    genesis_idt_make_gate(&idt[GENESIS_PIC_IRQ15_VECTOR], (uintptr_t)genesis_isr_47,
                          GENESIS_KERNEL_CS, GENESIS_INTERRUPT_GATE);
#endif
    const struct descriptor_table_ptr ptr = {
        .limit = (uint16_t)(sizeof(idt) - 1u), .base = (uint64_t)(uintptr_t)idt
    };
    __asm__ volatile ("lidt %0" : : "m"(ptr) : "memory");
}
uint64_t genesis_breakpoint_count(void) { return breakpoints; }
void genesis_interrupt_dispatch(const genesis_trap_frame_t *frame) {
    if (frame->vector == 3u) {
        ++breakpoints;
        return;
    }
#ifdef GENESIS_PIT_PROBE
    switch (frame->vector) {
    case GENESIS_PIC_IRQ0_VECTOR: genesis_pit_irq0(); return;
    case GENESIS_PIC_IRQ7_VECTOR: genesis_pic_irq7(); return;
    case GENESIS_PIC_IRQ15_VECTOR: genesis_pic_irq15(); return;
    }
#endif
    genesis_serial_write("GENESIS_EXCEPTION: vector=");
    genesis_serial_write_hex64(frame->vector);
    genesis_serial_write(" error=");
    genesis_serial_write_hex64(frame->error_code);
    genesis_serial_write(" rip=");
    genesis_serial_write_hex64(frame->rip);
    genesis_serial_write("\nGENESIS_PANIC: halted\n");
    for (;;) __asm__ volatile ("cli; hlt");
}
