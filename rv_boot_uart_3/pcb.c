#include "pcb.h"
#include "io2.h"
#include "config.h"

#define NULL (void*)0;

//stdin,stdoutについては初期化しない
void init_pcb(pcb *ptr,int pid){
    ptr->pid=pid;
    ptr->status=UNLOADED;
    for(int j=0;j<31;j++){
        ptr->reg[j]=0;
    }
}

void init_pipe(struct pipe *ptr,int pid){
    ptr->pid=pid;
    ptr->ridx=ptr->widx=0;
}

//block->memoffsetへの割り当てについては事前に行う
int load_program(pcb *block,unsigned int max_size){
    unsigned checksum = 0, wordcount = 0;
    unsigned entry_point = getint();
    //gpio->data = entry_point;
    unsigned section_count = getint();
    wordcount+= 2;
    checksum += entry_point + section_count;
    unsigned int program_size=0;
    for (int i = 0; i < section_count; ++i) {
        int addr = getint(), size = getint();
        if(addr+size>program_size)program_size=addr+size;
        if(program_size>max_size)break;
        wordcount += 2;
        checksum += addr + size;
        unsigned *paddr = (unsigned int *)(block->memoffset+addr);
        for (int i = 0; i < size; i += 4) {
            unsigned w = getint();  /// write to memory
            checksum += w;
            wordcount++;
            *(paddr++) = w;
            if (!(i & 0x3f)) {
                putbyte('|');
            }
        }
    }
    program_size+=0x2000;
    if(program_size>max_size){
        //putline("Error:out of range\n");
        return -1;
    }
    unsigned r_wordcount = getint();
    unsigned r_checksum = getint();

    if ((wordcount == r_wordcount) && (checksum == r_checksum)) {
        block->status=LOADED;
        block->pc=entry_point;
        block->reg[1]=program_size;
        block->memsize=program_size;
        //putline ("transfer successed\n");
        return 0;
    }
    else {
        //putline("Error:transfer failed\n");
        return -1;
    }
}

//inbuf構造体へ書き込み
//bufは物理アドレス
//successed ->return 0
//failed ->return -1
int write_pipe(unsigned char *buf,int n,struct pipe *dst){
    int size;
    if(dst->ridx<=dst->widx)size=(PIPE_BUFSIZE-dst->widx) + dst->ridx - 1;
    else size=dst->ridx-dst->widx-1;
    if(size<n)return -1;

    if(dst->widx+n<PIPE_BUFSIZE){
        for(int i=dst->widx;i<dst->widx+n;i++){
            dst->buf[i]=buf[i-dst->widx];
        }
        dst->widx+=n;
    }
    else{
        for(int i=dst->widx;i<PIPE_BUFSIZE;i++){
            dst->buf[i]=buf[i-dst->widx];
        }
        for(int i=0;i<dst->widx+n-PIPE_BUFSIZE;i++){
            dst->buf[i]=buf[i+PIPE_BUFSIZE-dst->widx];
        }
        dst->widx+=(n-PIPE_BUFSIZE);
    }
    return 0;
}

//WAITING状態のプロセスでinbuf構造体からプロセス内バッファへ転送
//バッファサイズ文字以下の、入力バッファに存在するデータを転送する
//転送したサイズを返す
int transfer_inbuf(struct internal_buf *inbuf){
    int transfer_size;

    //コピーするサイズを求める
    if(inbuf->src->ridx<=inbuf->src->widx){
        transfer_size=inbuf->src->widx-inbuf->src->ridx;
    }
    else{
        transfer_size=PIPE_BUFSIZE-inbuf->src->ridx+inbuf->src->widx;
    }
    if(inbuf->size<transfer_size){
        transfer_size=inbuf->size;
    }

    if(inbuf->src->ridx+transfer_size<PIPE_BUFSIZE){
        //直線状にコピー
        for(int i=0;i<transfer_size;i++){
            inbuf->ptr[i]=inbuf->src->buf[inbuf->src->ridx+i];
        }
        inbuf->src->ridx+=transfer_size;
    }
    else{
        //バッファ終端で折り返し
        for(int i=0;i<PIPE_BUFSIZE-inbuf->src->ridx;i++){
            inbuf->ptr[i]=inbuf->src->buf[inbuf->src->ridx+i];
        }
        for(int i=PIPE_BUFSIZE-inbuf->src->ridx;i<transfer_size;i++){
            inbuf->ptr[i]=inbuf->src->buf[inbuf->src->ridx+i-PIPE_BUFSIZE];
        }
        inbuf->src->ridx+=transfer_size-PIPE_BUFSIZE;
    }
    return transfer_size;
}