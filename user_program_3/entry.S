
  .section  .text.init
  .globl _start
_start:
  la t0, __bss_start
  la t1, _end
  beq t0, t1, 2f
1:
  sw zero, 0(t0)
  addi t0, t0, 4
  bne t0, t1, 1b
2:
  jal main
  mv a0,zero
  mv a1,zero
  .word 0x30300073 //MRAISE(0,0)
  .section .stack,"aw",@nobits
stack_top:
  .skip 0x2000
stack_bot:
