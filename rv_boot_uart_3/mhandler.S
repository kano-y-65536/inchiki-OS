  .text
  .globl _mhandler
_mhandler:
  csrrci zero,mstatus,0x8
  csrrw t0,0x100,t0

  sw ra,4*0(t0)
  sw sp,4*1(t0)
  sw gp,4*2(t0)
  sw tp,4*3(t0)
  //sw t0,4*4(t0)
  sw t1,4*5(t0)
  sw t2,4*6(t0)
  sw s0,4*7(t0)
  sw s1,4*8(t0)
  sw a0,4*9(t0)
  sw a1,4*10(t0)
  sw a2,4*11(t0)
  sw a3,4*12(t0)
  sw a4,4*13(t0)
  sw a5,4*14(t0)
  sw a6,4*15(t0)
  sw s7,4*16(t0)
  sw s2,4*17(t0)
  sw s3,4*18(t0)
  sw s4,4*19(t0)
  sw s5,4*20(t0)
  sw s6,4*21(t0)
  sw s7,4*22(t0)
  sw s8,4*23(t0)
  sw s9,4*24(t0)
  sw s10,4*25(t0)
  sw s11,4*26(t0)
  sw t3,4*27(t0)
  sw t4,4*28(t0)
  sw t5,4*29(t0)
  sw t6,4*30(t0)
  csrrw t1,0x100,zero
  sw t1,4*4(t0)

  csrrs t1,mepc,zero
  sw t1,4*31(t0)
  la sp,stack_bot
  j	mhandler