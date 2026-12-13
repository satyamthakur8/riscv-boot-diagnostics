OUTPUT_ARCH(riscv)
ENTRY(_start)
MEMORY { RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 128M }
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
    . = ORIGIN(RAM);
    .text : { KEEP(*(.text.boot)) *(.text .text.*) } > RAM :code
    .rodata : { *(.rodata .rodata.*) } > RAM :code
    .data : ALIGN(16) { *(.data .data.* .sdata .sdata.*) } > RAM :data
    .bss (NOLOAD) : ALIGN(8) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM :data
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    ASSERT(__bss_end <= __stack_top - 16384, "Insufficient stack space")
}
