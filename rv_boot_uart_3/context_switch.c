#include "pcb.h"
#include "io2.h"
#include "context_switch.h"
#include "config.h"
#include "system_call.h"

extern unsigned int pid;
extern pcb PCB[];
extern struct pipe PIPE[];

extern void _start_process(void *pcb_reg_ptr);

void start_process(){
    #ifdef DEBUG
    putline("process");putnum(pid);putline(" start\n");
    #endif
    PCB[pid].status=RUNNING;
    start_mtimer(PROCESSING_TIME);
    _start_process(&PCB[pid].reg);
    //返ってこない
}

#define NULL ((void *)0)
void finish_process(char *err){
    if(err==NULL){
        #ifdef DEBUG
        putbyte('p');putnum(pid);putline(" fin\n");
        #endif
    }
    else{
        putbyte('p');
        putnum(pid);
        putline(":error:");

        if((unsigned int)err+256<(unsigned int)(PCB[pid].memoffset)+PCB[pid].memsize)putnline(err,256);
        else putnline(err,PCB[pid].memsize+(unsigned int)(PCB[pid].memoffset)-(unsigned int)err);

        putbyte('\n');
    }
    PCB[pid].status=DONE;
    next_process();
    //返ってこない
}

//sp,pcは論理アドレス
void suspend_process(){
    #ifdef DEBUG
    putline("process");putnum(pid);putline(" is suspended\n");
    #endif
    PCB[pid].status=READY;
    next_process();
    //返ってこない
}

void next_process(){
    //PIPE[0],PIPE[1]とUARTの入出力
    hwio(&PIPE[0],&PIPE[1]);

    while(1){
        pid++;
        if(pid==MAXPROCESS||PCB[pid].status==UNUSED)pid=0;
        if(PCB[pid].status==WAITING||PCB[pid].status==NONBLOCKING_INPUT)input(&PCB[pid]);//必要があればPCB[pid].statusも更新される
        if(PCB[pid].status==READY)start_process();
    }
}