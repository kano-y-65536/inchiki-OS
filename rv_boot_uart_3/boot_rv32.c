#include "pcb.h"
#include "io2.h"
#include "context_switch.h"
#include "config.h"

pcb PCB[MAXPROCESS];
unsigned int pid;
struct pipe PIPE[MAXPIPE];//PIPE[0]はプロセス0の標準入出力かつUARTと接続

extern void _process_top;
extern void stack_top;

int main() {
    /// activate uart
#if 1
    init_io();

#else
    unsigned sw_in = *gpio;
    *gpio = sw_in;
    gpio[3] = sw_in;
    if (sw_in == 0) {
        * (unsigned short*)(uart + 4) = 1 | UART_PARAM;
    }
    else {
        * (unsigned short*)(uart + 4) = 1 | UART_PARAM_WITH_BAUD_SETTING(sw_in & 0xf);
    }
#endif
    //PCBとパイプを初期化
    int i;
    for(i=0;i<MAXPROCESS;i++){
        PCB[i].pid=-1;
        PCB[i].status=UNUSED;
    }
    for(i=0;i<MAXPIPE;i++){
        PIPE[i].pid=-1;
    }
    
    //プロセス0の起動
    pid=0;
    init_pcb(&PCB[0],0);
    PCB[0].memoffset=&_process_top;
    putline("Loading Process0...");
    while(load_program(&PCB[0],(unsigned int)&stack_top-(unsigned int)&_process_top)!=0);
    putline("Process0 is loaded\n");
    init_pipe(&PIPE[0],0);
    init_pipe(&PIPE[1],0);
    PCB[0].stdin=&PIPE[0];
    PCB[0].stdout=&PIPE[1];
    PCB[0].status=READY;
    init_mtimer();

    /*
    for(int i=0;i<MAXPROCESS;i++){
        PCB[i].memoffset=border;
        while(load_program(&PCB[i],(unsigned int)&stack_top-(unsigned int)border)!=0);
        border+=PCB[i].memsize;
    }
    */

    
    start_process();
}

