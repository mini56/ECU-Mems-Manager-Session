/* SPDX-License-Identifier: GPL-2.0-only */
/* Single ARM RAM segment, no user firmware. Separate stack gap. */
ENTRY(_start)
PHDRS { ram PT_LOAD FLAGS(5); }
SECTIONS {
    . = 0x80000000;
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } :ram
    .data : { *(.data .data.*) } :ram
    .bss : { *(.bss .bss.*) *(COMMON) } :ram
    ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "unexpected writable loader data")
    ASSERT(SIZEOF(.text) <= 0x6000, "loader overlaps reserved stack gap")
    .ARM.attributes 0 : { *(.ARM.attributes) } :NONE
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
