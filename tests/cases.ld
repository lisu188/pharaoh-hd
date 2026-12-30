ENTRY(start)
SECTIONS {
  . = 0x100000;
  .text : { *(.boot) *(.text*) *(.rodata*) }
  . = ALIGN(4096);
  .data : { *(.data*) *(.bss*) *(COMMON) }
  . = 0x400000;
  .logic : { *(.logic) }
  . = 0x1500000;
  .resources : { *(.resources) }
  . = 0x1c00000;
  .original : { *(.original) }
  . = 0x2000000;
  .offline : { *(.offline) }
  . = 0x2c00000;
  .art : { *(.art) }
  . = 0x10001000;
  .pharaoh_mod : { *(.pharaoh_mod) }
  /DISCARD/ : { *(.note*) *(.comment*) *(.eh_frame*) }
}
