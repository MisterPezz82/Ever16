OUTPUT_ARCH(m68k)
MEMORY { ROM (rx) : ORIGIN = 0x50000, LENGTH = 0xffe0
 RAM (rwx) : ORIGIN = 0xffff0000, LENGTH = 0x8000
 HOT (rwx) : ORIGIN = 0xffff8000, LENGTH = 0x3f00 }
SECTIONS {
 .text : { *(.jump) *(.text*) *(.rodata*) } > ROM
 .data : { *(.data*) } > ROM
 .cold (NOLOAD) : { *(.cold*) } > RAM
 .bss (NOLOAD) : { *(.bss*) *(COMMON) } > HOT
 ASSERT(SIZEOF(.data)==0,"no initialised data")
 ASSERT(SIZEOF(.cold)<=0x8000,"too much cold memory")
 ASSERT(SIZEOF(.bss)<=0x3c00,"too much memory")
 /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
