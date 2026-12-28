OUTPUT_ARCH(m68k)
MEMORY { ROM (rx) : ORIGIN = 0, LENGTH = 0xffe0
 RAM (rwx) : ORIGIN = 0xffff0000, LENGTH = 0x8000
 HOT (rwx) : ORIGIN = 0xffff8000, LENGTH = 0x7c00 }
SECTIONS {
 .text : { *(.jump) *(.text*) *(.rodata*) } > ROM
 .data : { *(.data*) } > ROM
 .cold (NOLOAD) : { *(.cold*) } > RAM
 .bss (NOLOAD) : { *(.bss*) *(COMMON) } > HOT
 ASSERT(SIZEOF(.data)==0,"no initialised data")
 /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
