.section .boot,"ax"
.global start
.align 4
.long 0x1badb002,0,-0x1badb002
start:
  cld
  mov $0x1a00000, %esp
  fninit
  call run_tests
  mov $16,%eax
  out %eax,$0xf4
  hlt
.include "logic.s"

.section .original,"a"
.incbin "Pharaoh.exe",0,0x16f000

# Link the cross build's text and read-only data at their preferred addresses.
# The driver checks this specific layout and import order before booting.
.section .pharaoh_mod,"ax"
.incbin "mod-sections.bin"
.org 0x2054
.long game_module, this_process, protect_page, flush_code, record_log
.section .note.GNU-stack,"",@progbits
