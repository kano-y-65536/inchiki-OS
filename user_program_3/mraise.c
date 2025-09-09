#include "mraise.h"

void sys_exit(char *msg){
	#ifndef NATIVE_MODE
	asm volatile("mv a1,a0");
	asm volatile("li a0,0x0");
	MRAISE();
	#endif
}