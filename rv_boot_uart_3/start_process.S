
  .section  .text
  .globl _start_process
_start_process:
  lw t0,4*31(a0) //pcb.pc
  csrrw zero,mepc,t0
  lw t0,4*32(a0) //pcb.memoffset
  csrrw zero,0x200,t0
  lw t0,4*33(a0) //pcb.memsize
  csrrw zero,0x201,t0

  csrrsi zero,0x300,0x2 //mstatus[1]=1

  //load value of a0 to sscratch
  lw t0,4*9(a0)
  csrrw zero,0x100,t0

  lw ra,4*0(a0)
  lw sp,4*1(a0)
  lw gp,4*2(a0)
  lw tp,4*3(a0)
  lw t0,4*4(a0)
  lw t1,4*5(a0)
  lw t2,4*6(a0)
  lw s0,4*7(a0)
  lw s1,4*8(a0)
  //lw a0,4*9(a0)
  lw a1,4*10(a0)
  lw a2,4*11(a0)
  lw a3,4*12(a0)
  lw a4,4*13(a0)
  lw a5,4*14(a0)
  lw a6,4*15(a0)
  lw s7,4*16(a0)
  lw s2,4*17(a0)
  lw s3,4*18(a0)
  lw s4,4*19(a0)
  lw s5,4*20(a0)
  lw s6,4*21(a0)
  lw s7,4*22(a0)
  lw s8,4*23(a0)
  lw s9,4*24(a0)
  lw s10,4*25(a0)
  lw s11,4*26(a0)
  lw t3,4*27(a0)
  lw t4,4*28(a0)
  lw t5,4*29(a0)
  lw t6,4*30(a0)

  //swap
  csrrw a0,0x100,a0

  mret