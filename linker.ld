/* RP2040: 2 MiB flash (Pico/Pico W), 264 KiB SRAM. */
ENTRY(Reset_Handler)
MEMORY {
    FLASH (rx) : ORIGIN = 0x10000000, LENGTH = 2048K
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 264K
}
SECTIONS {
    .boot2 ORIGIN(FLASH) : {
        KEEP(*(.boot2))
        . = ORIGIN(FLASH) + 252;
        LONG(0); /* patched with ROM CRC by tools/pack.py */
    } > FLASH
    .vectors ORIGIN(FLASH) + 256 : { KEEP(*(.vectors)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .init_array : {
        . = ALIGN(4); __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*))) KEEP(*(.init_array))
        __init_array_end = .;
    } > FLASH
    .data : {
        . = ALIGN(4); __data_start = .; *(.data*) . = ALIGN(4); __data_end = .;
    } > RAM AT> FLASH
    __data_load = LOADADDR(.data);
    .bss (NOLOAD) : {
        . = ALIGN(4); __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .;
    } > RAM
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) *(.comment*) }
}
ASSERT(SIZEOF(.boot2) == 256, "Invalid boot2 size")
ASSERT(ADDR(.vectors) == 0x10000100, "Invalid vector address")
ASSERT(__bss_end <= __stack_top - 4096, "Reserve at least 4 KiB stack")
