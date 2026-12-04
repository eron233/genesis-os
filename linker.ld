ENTRY(_start)
SECTIONS {
    . = 1M;
    genesis_image_start = .;
    .multiboot : { KEEP(*(.multiboot)) }
    . = ALIGN(4096);
    .text : { *(.text .text.* .ltext .ltext.*) }
    . = ALIGN(4096);
    .rodata : { *(.rodata .rodata.* .lrodata .lrodata.*) }
    . = ALIGN(4096);
    .data : { *(.data .data.* .ldata .ldata.*) }
    . = ALIGN(4096);
    .bss : { *(COMMON) *(.bss .bss.* .lbss .lbss.*) }
    genesis_image_end = ALIGN(4096);
    ASSERT(genesis_image_end <= 0x40000000, "kernel exceeds bootstrap map")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
