ENTRY(_start)
SECTIONS {
 . = 0x04000000;
 .text : { *(.text.start) *(.text*) *(.rodata*) }
 .data : { *(.data*) }
 . = 0x00012000;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 ASSERT(. < 0x00016000, "control overlaps page table")
}
