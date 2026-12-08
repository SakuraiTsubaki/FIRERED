ENTRY(_start)
MEMORY { ROM (rx) : ORIGIN = 0x09000000, LENGTH = 16M
         RAM (rw) : ORIGIN = 0x02000000, LENGTH = 256K }
SECTIONS {
 .text : { KEEP(*(.text.boot)) *(.text*) *(.rodata*) } > ROM
 .bss (NOLOAD) : { . = ALIGN(4); __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.ARM.attributes*) }
}
