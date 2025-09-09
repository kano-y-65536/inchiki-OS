#include "pcb.h"
#include "io2.h"
#include "context_switch.h"
#include "system_call.h"
#include "config.h"

extern pcb PCB[];
extern struct pipe PIPE[];
extern unsigned int pid;
#define NULL (void *)0
extern void stack_top;

#define a0 PCB[pid].reg[9]
#define a1 PCB[pid].reg[10]
#define a2 PCB[pid].reg[11]
#define a3 PCB[pid].reg[12]
#define a4 PCB[pid].reg[13]
void system_call(){
    #ifndef NATIVE_MODE
    switch(a0){
        case FINISH_PROCESS:
                if(a1<PCB[pid].memsize){
                    if(a1==0)finish_process(NULL);
                    char *cp=(char *)PCB[pid].memoffset+a1;
                    finish_process(cp);
                }
                else finish_process("uncertain error");
            break;
        case PPC:
            switch(a1){
                case PPC_MAKE_PROCESS:
                    a0=PPC_make_process(a2,a3);
                    break;
                case PPC_DELETE_PROCESS:
                    a0=PPC_delete_process(a2);
                    break;
                case PPC_GET_PROCESSSTATUS:
                    a0=PPC_get_processstatus(a2);
                    break;
                case PPC_SET_PROCESSSTATUS:
                    a0=PPC_set_processstatus(a2,a3);
                    break;
                case PPC_GET_STDIN:
                    a0=PPC_get_stdin(a2);
                    break;
                case PPC_SET_STDIN:
                    a0=PPC_set_stdin(a2,a3);
                    break;
                case PPC_GET_STDOUT:
                    a0=PPC_get_stdout(a2);
                    break;
                case PPC_SET_STDOUT:
                    a0=PPC_set_stdout(a2,a3);
                    break;
                case PPC_LOAD_PROGRAM:
                    a0=PPC_load_program(a2);
                    break;
                case PPC_MAKE_PIPE:
                    a0=PPC_make_pipe();
                    break;
                case PPC_DELETE_PIPE:
                    a0=PPC_delete_pipe(a2);
                    break;
            }
            break;
        case IN:
            if(a2<PCB[pid].memsize&&a2+a3<=PCB[pid].memsize){
                struct pipe *src=pipeid2ptr(a4);
                if(src!=NULL&&src->pid==pid){
                    PCB[pid].inbuf.src=src;
                    PCB[pid].inbuf.ptr=a2+PCB[pid].memoffset;
                    PCB[pid].inbuf.size=a3;
                    if(a1==0)PCB[pid].status=NONBLOCKING_INPUT;
                    else PCB[pid].status=WAITING;
                    next_process();//帰ってこない
                }
            }
            a0=-1;
            break;
        case OUT:
            if(a1<PCB[pid].memsize&&a1+a2<=PCB[pid].memsize){
                struct pipe *dst=pipeid2ptr(a3);
                if(dst!=NULL){
                    a0=write_pipe(a1+PCB[pid].memoffset,a2,dst);
                }
                else a0=-1;
            }
            else a0=-1;
            break;
    }
    suspend_process();
    #endif
}




int PPC_make_process(){
    int new_pid=1;
    while(new_pid<MAXPROCESS&&PCB[new_pid].pid!=-1)new_pid++;
    if(new_pid==MAXPROCESS)return -1;

    init_pcb(&PCB[new_pid],new_pid);
    return new_pid;
}

int PPC_delete_process(unsigned int tpid){
    if(0<tpid&&tpid<MAXPROCESS){
        for(int i=0;i<MAXPIPE;i++){
            if(PIPE[i].pid==tpid)PIPE[i].pid=-1;
        }
        PCB[tpid].pid=-1;
        PCB[tpid].status=UNUSED;
        return 0;
    }
    else return -1;
}

int PPC_get_processstatus(unsigned int tpid){
    if(0<tpid&&tpid<MAXPROCESS){
        return PCB[tpid].status;
    }
    else return -1;
}

int PPC_set_processstatus(unsigned int tpid,unsigned int status){
    if(0<tpid&&tpid<MAXPROCESS){
        unsigned int cs=PCB[tpid].status;
        //LOADED->READY、一時停止/再開、終了のみを許可
        if((cs==LOADED&&status==READY)||(cs==STOPPED||status==STOPPED||status==DONE)){
            PCB[tpid].status=status;
            return 0;
        }
    }
    return -1;
}

int PPC_get_stdin(unsigned int tpid){
    if(0<tpid&&tpid<MAXPROCESS){
        return ptr2pipeid(PCB[tpid].stdin);
    }
    else return -1;
}

int PPC_set_stdin(unsigned int tpid,unsigned int pipeid){
    struct pipe *ptr=pipeid2ptr(pipeid);
    if(ptr!=NULL){
        ptr->pid=tpid;
        PCB[tpid].stdin=ptr;
        return 0;
    }
    return -1;
}

int PPC_get_stdout(unsigned int tpid){
    if(0<tpid&&tpid<MAXPROCESS){
        return ptr2pipeid(PCB[tpid].stdout);
    }
    else return -1;
}

int PPC_set_stdout(unsigned int tpid,unsigned int pipeid){
    struct pipe *ptr=pipeid2ptr(pipeid);
    if(ptr!=NULL){
        PCB[tpid].stdout=ptr;
        return 0;
    }
    return -1;
}

int PPC_load_program(unsigned int tpid){
    if(0<tpid&&tpid<MAXPROCESS){
        if(PCB[tpid].status==UNLOADED&&PCB[tpid-1].status>UNLOADED){
            PCB[tpid].memoffset=PCB[tpid-1].memoffset+PCB[tpid-1].memsize;
            return load_program(&PCB[tpid],(unsigned int)&stack_top-(unsigned int)PCB[tpid].memoffset);
        }
    }
    return -1;
}

int PPC_make_pipe(){
    int pipeid;
    for(pipeid=2;pipeid<MAXPIPE;pipeid++){
        if(PIPE[pipeid].pid==-1)break;
    }

    if(pipeid==MAXPIPE)return -1;
    else{
        init_pipe(&PIPE[pipeid],pid);
        return pipeid;
    }
}

//基本的に使わない
int PPC_delete_pipe(unsigned int pipeid){
    if(2<=pipeid&&pipeid<MAXPIPE){
        PIPE[pipeid].pid=-1;
        return 0;
    }
    return -1;
}



//パイプIDからポインタへ変換
//存在しない場合はNULLを返す
struct pipe *pipeid2ptr(unsigned int pipeid){
    if(pipeid==0)return PCB[pid].stdin;
    if(pipeid==1)return PCB[pid].stdout;
    if(pipeid<MAXPIPE)return &PIPE[pipeid];
    return NULL;
}

//パイプポインタからパイプIDへ変換
int ptr2pipeid(struct pipe *ptr){
    if((unsigned int)PIPE<=(unsigned int)ptr&&(unsigned int)ptr<(unsigned int)&PIPE[MAXPIPE]){
        unsigned int offset_byte=((unsigned int)ptr-(unsigned int)PIPE);
        if(offset_byte%sizeof(struct pipe)==0)return offset_byte/sizeof(struct pipe);
    }   
    return -1;
}

//入力処理を実施
//同時にPCBのステータスが更新される
void input(pcb *ptr){
    if(PIPE_EMPTY((*(ptr->inbuf.src)))){
        if(ptr->status==NONBLOCKING_INPUT){
            ptr->reg[9]=0;
            ptr->status=READY;
        }
    }
    else{
        int byte=transfer_inbuf(&(ptr->inbuf));
        ptr->reg[9]=byte;
        ptr->status=READY;
    }
}