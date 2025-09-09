#define UNUSED 0
#define UNLOADED 1
#define LOADED 2
#define READY 3
#define RUNNING 4
#define WAITING 5
#define NONBLOCKING_INPUT 6
#define STOPPED 7
#define DONE 8

#define PIPE_BUFSIZE 1024

struct pipe{
    int ridx,widx;
    unsigned char buf[PIPE_BUFSIZE];
    signed char pid;//-1で未使用
};

struct internal_buf{
    unsigned char *ptr;//物理アドレス
    int size;
    struct pipe *src;
};

typedef struct{
    signed char pid;//-1で未使用
    unsigned char status;
    unsigned int reg[31];
    unsigned int pc;
    void *memoffset;
    unsigned int memsize;
    struct pipe *stdin;
    struct pipe *stdout;
    struct internal_buf inbuf;
}pcb;

void init_pcb(pcb *ptr,int pid);
void init_pipe(struct pipe *ptr,int pid);
#define PIPE_FULL(pipe) ((pipe.ridx==pipe.widx+1)||(pipe.ridx==0&&pipe.widx==PIPE_BUFSIZE-1))
#define PIPE_EMPTY(pipe) (pipe.ridx==pipe.widx)
int load_program(pcb *block,unsigned int max_size);
int write_pipe(unsigned char *buf,int n,struct pipe *dst);
int transfer_inbuf(struct internal_buf *inbuf);
