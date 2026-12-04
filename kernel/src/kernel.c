/* Experimental stage-0 kernel: VGA + COM1 only. */
#include <stddef.h>
#include <stdint.h>
#include "scheduler.h"
#include "serial.h"
#include "idt.h"
#include "boot_memory.h"
#include "cpu_x86.h"
#include "frame_pool.h"

#ifdef GENESIS_PIT_PROBE
#include "pit_probe.h"
#endif

#if GENESIS_RUST_ABI
extern uint64_t genesis_rust_abi_probe(uint64_t value);
#endif

extern const uint8_t genesis_image_start[], genesis_image_end[];

static volatile uint16_t *const vga = (volatile uint16_t *)(uintptr_t)0xB8000;
static size_t cursor;
static void print(const char *s, uint8_t color) {
    genesis_serial_write(s);
    while (*s) {
        if (*s == '\n') { cursor += 80 - cursor % 80; ++s; continue; }
        if (cursor >= 80u * 25u) cursor = 0;
        vga[cursor++] = ((uint16_t)color << 8) | (uint8_t)*s++;
    }
}
static void print_number(uint64_t value) {
    char number[21];
    size_t end = sizeof(number) - 1u;
    number[end] = '\0';
    do {
        number[--end] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    print(number + end, 0x07);
}
static void report_range(const char *label, genesis_memory_range_t range) {
    genesis_serial_write(label);
    genesis_serial_write_hex64(range.begin);
    genesis_serial_write(" ");
    genesis_serial_write_hex64(range.end);
    genesis_serial_write("\n");
}
void kernel_main(uint32_t boot_info) {
    genesis_serial_init();
    for (size_t i = 0; i < 80u * 25u; ++i) vga[i] = 0x0720;
    print("GENESIS_BOOT_STAGE0: x86_64 long mode\n", 0x0F);
    char vendor[13];
    genesis_cpu_signature_t cpu;
    if (!genesis_cpu_read(vendor, &cpu)) {
        print("GENESIS_CPU_CHECK: FAIL\n", 0x0C);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    print("GENESIS_CPU_VENDOR: ", 0x07);
    print(vendor, 0x07);
    print("\nGENESIS_CPU_SIGNATURE: ", 0x07);
    print_number(cpu.family);
    print(".", 0x07);
    print_number(cpu.model);
    print(".", 0x07);
    print_number(cpu.stepping);
    print("\n", 0x07);
    genesis_interrupts_init();
    __asm__ volatile ("int3");
    if (genesis_breakpoint_count() != 1u) {
        print("GENESIS_IDT_CHECK: FAIL\n", 0x0C);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    print("GENESIS_IDT_CHECK: OK\n", 0x0A);
    genesis_boot_memory_t memory;
    genesis_boot_metadata_t metadata;
    if (!genesis_boot_memory_from_multiboot(boot_info, &memory, &metadata) || !memory.usable_bytes) {
        print("GENESIS_MEMORY_MAP_CHECK: FAIL\n", 0x0C);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    print("GENESIS_MEMORY_MAP_CHECK: OK\n", 0x0A);
    print("GENESIS_MEMORY_MAP_ENTRIES: ", 0x07);
    print_number(memory.entries);
    print("\nGENESIS_MEMORY_MAP_USABLE_BYTES: ", 0x07);
    print_number(memory.usable_bytes);
    print("\n", 0x07);
    report_range("GENESIS_IMAGE_RANGE: ", (genesis_memory_range_t){
        (uintptr_t)genesis_image_start, (uintptr_t)genesis_image_end
    });
    report_range("GENESIS_MB_PREFIX: ", metadata.info_prefix);
    report_range("GENESIS_MB_MAP: ", metadata.map);
    if (!genesis_frame_pool_boot_selfcheck()) {
        print("GENESIS_FRAME_POOL_CHECK: FAIL\n", 0x0C);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    print("GENESIS_FRAME_POOL_CHECK: OK\n", 0x0A);
    print("Kernel independente carregado (modo longo, 64 bits).\n", 0x0A);
    print("Memoria temporaria: identidade 1 GiB. Sem usuario, drivers ou disco.\n", 0x07);
    print("Proximo: alocacao fisica, heap, processos e syscalls.\n", 0x07);
    genesis_scheduler_t s;
    genesis_scheduler_init(&s);
    genesis_scheduler_add(&s, 100);
    genesis_scheduler_add(&s, 200);
    if (genesis_scheduler_next(&s) == 100 && genesis_scheduler_next(&s) == 200)
        print("GENESIS_SCHEDULER_CHECK: OK\n", 0x0A);
    else print("GENESIS_SCHEDULER_CHECK: FAIL\n", 0x0C);
#if GENESIS_RUST_ABI
    if (genesis_rust_abi_probe(0u) != UINT64_C(0x47454e4553495301) ||
        genesis_rust_abi_probe(1u) != UINT64_C(0x47454e45534b5301) ||
        genesis_rust_abi_probe(UINT64_MAX) != ~UINT64_C(0x47454e4553495301)) {
        print("GENESIS_RUST_ABI_CHECK: FAIL\n", 0x0C);
        for (;;) __asm__ volatile ("cli; hlt");
    }
    print("GENESIS_RUST_ABI_CHECK: OK\n", 0x0A);
#endif
#ifdef GENESIS_PIT_PROBE
    print("GENESIS_PIT_WAIT: IRQ0\n", 0x07);
    const uint64_t timer_ticks = genesis_pit_probe();
    print("GENESIS_PIT_TICKS: ", 0x07);
    print_number(timer_ticks);
    print("\n", 0x07);
    print("GENESIS_PIT_CHECK: OK\n", 0x0A);
#endif
    print("GENESIS_KERNEL_READY: stage0 exception bootstrap\n", 0x0A);
    print("Sistema parado com seguranca (hlt).\n", 0x07);
    for (;;) __asm__ volatile ("cli; hlt");
}
