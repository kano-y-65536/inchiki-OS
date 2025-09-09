#include "mraise.h"
#include "sys_io.h"
#include "PPC.h"
#include "shell.h"
#include <string.h>


struct program PROGRAM[MAXPROCESS];
struct terminal TERMINAL[MAXPROCESS];//TERMINAL[0]はシェル操作用
struct context context;
#define LOG(n) &TERMINAL[n].log

void init_program(struct program *p){
    memset(p,0,sizeof(struct program)-sizeof(int));
    p->status_before_pausing=STOPPED;
}

void init_terminal(struct terminal *t){
    memset(t->tag,0,NAMEBUFSIZE);
    t->log.w=0;
    t->log.full=0;
}

//log構造体の循環バッファを直線状に直す
//返り値は文字数
unsigned int log2buf(struct log *log,char *buf){
    unsigned int n;
    if(log->full){
        n=LOG_BUFSIZE;
        unsigned int front_len=LOG_BUFSIZE-(unsigned int)log->w;
        memcpy(buf,&log->buf[log->w],front_len);
        memcpy(&buf[front_len],log->buf,log->w);
    }
    else{
        n=log->w;
        memcpy(buf,log->buf,n);
    }
    return n;
}

//n<=LOG_BUFSIZE, append!='\0'でbuf[0:n-1]に加えてappendを書き込み
void write_log(struct log *log,char *buf,unsigned int n,char append){
    unsigned int front_len=LOG_BUFSIZE-log->w,wlen;
    if(append=='\0')wlen=n;
    else wlen=n+1;

    if(wlen<=front_len){
        memcpy(&log->buf[log->w],buf,n);
        if(append!='\0')log->buf[log->w+n]=append;
    }
    else{
        memcpy(&log->buf[log->w],buf,front_len);
        memcpy(log->buf,&buf[front_len],n-front_len);
        if(append!='\0')log->buf[n-front_len]=append;
    }
    log->w+=wlen;
    if(LOG_BUFSIZE<=log->w){
        log->full=1;
        log->w-=LOG_BUFSIZE;
    }
}
//固定文をログと画面に出力
#define clputs(constant,log) do{\
    write_log(log,constant,sizeof(constant)-1,'\0');\
    sys_puts_constant(constant);\
    }while(0)
//strbuf sbをログと画面に出力　sbへの書き込みはsprintfで行う
#define sblputs(sb,log) do{\
    write_log(log,sb.s,sb.cur,'\0');\
    sys_puts(sb.s,sb.cur);\
    }while(0)

//プログラム名からPIDへ変換(エラーで0)
unsigned int pname2pid(char *name){
    unsigned int pid=0;
    while(pid<MAXPROCESS&&strncmp(name,PROGRAM[pid].name,NAMEBUFSIZE)!=0)pid++;
    if(pid<MAXPROCESS){
        return pid;
    }
    else{
        return 0;
    }
}



void _switch(char *buf,unsigned int n){
    DEF_CMD_LEN(switch);
    int parse_error=1;
    if(CMDLEN+1<n){
        int i=CMDLEN+1;
        while(i<n&&'0'<=buf[i]&&buf[i]<='9')i++;
        if(i>CMDLEN+1&&(i==n||buf[i]==' ')){
            int tid=0;
            for(int j=CMDLEN+1;j<i;j++){
                tid*=10;
                tid+=buf[j]-'0';
            }
            if(tid<MAXPROCESS&&TERMINAL[tid].tag[0]!='\0'){
                context.current_terminalid=tid;
                char buf[LOG_BUFSIZE];
                unsigned int len=log2buf(LOG(tid),buf);
                sys_puts(buf,len);
            }
            else sys_printf("switch:terminal[%d] don't exist\n",tid);
            parse_error=0;
        }
    }
    if(parse_error)sys_puts_constant("switch:invalid argument\n");
}

void _ls(char *_,unsigned int __){
    sys_puts_constant("[terminal]\n");
    for(int i=0;i<MAXPROCESS;i++){
        if(TERMINAL[i].tag[0]!='\0'){
            int j=0;
            while(PROGRAM[j].tid!=i)j++;
            if(PROGRAM[j].status_before_pausing==STOPPED)sys_printf("%d:%s (NOT PAUSED)\n",i,TERMINAL[i].tag);
            else sys_printf("%d:%s (PAUSED)\n",i,TERMINAL[i].tag);
        }
    }
    sys_puts_constant("\n[loaded program]\n");
    for(int i=1;i<MAXPROCESS;i++){
        if(PROGRAM[i].name[0]!='\0'&&PROGRAM[i].tid==0)sys_printf("%s\n",PROGRAM[i].name);
    }
}

void _load(char *buf,unsigned int n){
    DEF_CMD_LEN(load);
    write_log(LOG(0),buf,n,'\n');
    int argerr=1;
    if(n>CMDLEN+1){
        //プログラム名を取得
        int i=CMDLEN+1;
        while(i<n&&buf[i]!=' ')i++;
        if(i>CMDLEN+1){
            argerr=0;
            int namelen=i-(CMDLEN+1);
            char name[namelen+1];
            strncpy(name,&buf[CMDLEN+1],namelen);
            name[namelen]='\0';
            if(namelen<NAMEBUFSIZE){
                //プログラム名の重複を確認
                int j=0;
                while(j<MAXPROCESS&&strncmp(PROGRAM[j].name,name,namelen)!=0)j++;
                if(j==MAXPROCESS){
                    int pid=PPC_make_process();
                    int oserr=1;
                    if(pid>0){
                        clputs(">",&TERMINAL[0].log);
                        if(PPC_load_program(pid)==0){
                            oserr=0;
                            strncpy(PROGRAM[pid].name,name,namelen);
                            strbuf sb;
                            sprintf(&sb,"\n%s is loaded\n",name);
                            sblputs(sb,LOG(0));
                        }
                    }
                    if(oserr)clputs("\nload:OS error\n",LOG(0));
                }
                else{
                    strbuf sb;
                    sprintf(&sb,"load:program name \"%s\" is already used\n",name);
                    sblputs(sb,LOG(0));
                }
            }
            else{
                strbuf sb;
                sprintf(&sb,"load:program name \"%s\" is too long\n",name);
                sblputs(sb,LOG(0));
            }
        }
    }
    if(argerr){
        clputs("load:invalid argument\n",&TERMINAL[0].log);
    }
}

void _launch(char *buf,unsigned int n){
    DEF_CMD_LEN(launch);
    write_log(LOG(0),buf,n,'\n');
    unsigned int pid[MAXPROCESS];
    strbuf sb;

    //引数のパース
    int name_start=CMDLEN+1,name_end,count=0,namelen;
    char namebuf[NAMEBUFSIZE];
    while(name_start<n){
        name_end=name_start;
        while(name_end<n&&buf[name_end]!='|')name_end++;
        namelen=name_end-name_start;
        if(namelen<NAMEBUFSIZE){
            strncpy(namebuf,&buf[name_start],namelen);
            namebuf[namelen]='\0';
            pid[count]=pname2pid(namebuf);
            if(pid[count]==0){
                sprintf(&sb,"launch:program \"%s\" do not exist\n",namebuf);
                sblputs(sb,LOG(0));
                count=0;
                break;
            }
        }
        else{
            buf[name_end]='\0';
            sprintf(&sb,"launch:program \"%s\" do not exist\n",&buf[name_start]);
            sblputs(sb,LOG(0));
            count=0;
            break;
        }
        count++;
        name_start=name_end+1;
    }
    
    //プログラムの確認
    int err=0;
    for(int j=0;j<count;j++){
        if(PROGRAM[pid[j]].tid>0){
            sprintf(&sb,"launch:program \"%s\" has already started\n",PROGRAM[pid[j]].name);
            sblputs(sb,LOG(0));
            err=1;
            break;
        }
    }
    if(err==0&&count>0){
        //処理を開始
        int tid=1;
        while(TERMINAL[tid].tag[0]!='\0')tid++;
        if(n-(CMDLEN+1)<NAMEBUFSIZE)strncpy(TERMINAL[tid].tag,&buf[CMDLEN+1],n-(CMDLEN+1));
        else strncpy(TERMINAL[tid].tag,&buf[CMDLEN+1],NAMEBUFSIZE-1);
        int pipe[count+1];
        for(int j=0;j<count+1;j++)pipe[j]=PPC_make_pipe();//エラー処理は省略,プロセス作成に成功しているならば基本的に起こらない
        TERMINAL[tid].in=pipe[0];
        TERMINAL[tid].out=pipe[count];
        
        for(int j=0;j<count;j++){
            PROGRAM[pid[j]].tid=tid;
            PPC_set_stdin(pid[j],pipe[j]);//エラー処理は省略,基本的に起こらない
            PPC_set_stdout(pid[j],pipe[j+1]);//エラー処理は省略,基本的に起こらない
            PPC_set_processstatus(pid[j],READY);//エラー処理は省略,基本的に起こらない
        }
        sprintf(&sb,"launch:terminal[%d] started\n",tid);
        sblputs(sb,LOG(0));
    }
}

int __in(char *buf,unsigned int n){
    #ifndef NATIVE_MODE
	asm volatile("mv a2,a1");//n
	asm volatile("mv a1,a0");//buf
	asm volatile("li a0,0x3");//OUT
	asm volatile("mv a3,%0"::"r"(TERMINAL[context.current_terminalid].in));
    MRAISE();
    #endif
}

void _in(char *buf,unsigned int n){
    DEF_CMD_LEN(in);
    write_log(LOG(context.current_terminalid),buf,n,'\n');
    if(context.current_terminalid>0){
        if(n>CMDLEN+1){
            int result=__in(&buf[CMDLEN+1],n-(CMDLEN+1));
            if(result<0){
                clputs("in:OS error\n",LOG(context.current_terminalid));
            }
        }
    }
    else clputs("in:current terminal id is 0\n",LOG(0));
}

void _pause(char *buf,unsigned int n){
    write_log(LOG(context.current_terminalid),buf,n,'\n');
    if(context.current_terminalid>0){
        for(int pid=1;pid<MAXPROCESS;pid++){
            if(PROGRAM[pid].tid==context.current_terminalid){
                unsigned int cur_status=PPC_get_processstatus(pid);//エラー処理省略
                PPC_set_processstatus(pid,PROGRAM[pid].status_before_pausing);//エラー処理省略
                PROGRAM[pid].status_before_pausing=cur_status;
                strbuf sb;
                if(cur_status!=STOPPED)sprintf(&sb,"\"%s\" is posed\n",PROGRAM[pid].name);
                else sprintf(&sb,"\"%s\" is restarted\n",PROGRAM[pid].name);
                sblputs(sb,LOG(context.current_terminalid));
            }
        }
    }
    else clputs("in:current terminal id is 0\n",LOG(0));
}

void _clear(char *buf,unsigned int n){
    write_log(LOG(0),buf,n,'\n');
    context.current_terminalid=0;
    for(int i=1;i<MAXPROCESS;i++){
        if(PROGRAM[i].name[0]!='\0'){
            PPC_delete_process(i);//エラー処理省略
            init_program(&PROGRAM[i]);
        }
        if(TERMINAL[i].tag[0]!='\0'){
            PPC_delete_pipe(TERMINAL[i].out);//エラー処理省略
            init_terminal(&TERMINAL[i]);
        }
    }
    clputs("all program is cleared\n",LOG(0));
}

//buf上nbyteの文字列を解釈する
void parse_userinput(char *buf,unsigned int n){
    if(0){}
    CALL_BACK(buf,switch,n)
    CALL_BACK(buf,ls,n)
    CALL_BACK(buf,load,n)
    CALL_BACK(buf,launch,n)
    CALL_BACK(buf,in,n)
    CALL_BACK(buf,pause,n)
    CALL_BACK(buf,clear,n)
    else {
        /*
        char _buf[n+1];
        strncpy(_buf,buf,n);
        _buf[n]='\0';
        char _cbuf[context.w+1];
        strncpy(_cbuf,context.line,context.w);
        _cbuf[context.w]='\0';
        sys_printf("shell:syntax error(context.w=%x,cbuf:%s,buf:%s)\n",context.w,context.line,_buf);*/
        sys_puts_constant("shell:syntax error\n");
    }
}

/*
//最大1023文字
//返り値は入力された文字数(エラーで-1)
int __input(unsigned int blocking,char *buf,unsigned int size,unsigned int pipeid){
    #ifndef NATIVE_MODE
    asm volatile("mv a4,a3");//size
	asm volatile("mv a3,a2");//size
	asm volatile("mv a2,a1");//buf
	asm volatile("mv a1,a0");//blocking
	asm volatile("li a0,0x2");//IN
    MRAISE();
    #endif
}
*/

int main(){
    //初期化
    strcpy(PROGRAM[0].name,"shell");
    PROGRAM[0].tid=0;
    for(int i=0;i<MAXPROCESS;i++)init_program(&PROGRAM[i]);
    strcpy(TERMINAL[0].tag,"shell");
    TERMINAL[0].in=TERMINAL[0].out=0;
    TERMINAL[0].log.full=TERMINAL[0].log.w=0;
    context.current_terminalid=context.w=0;

    char buf[LOG_BUFSIZE];
    int buflen;
    clputs("shell start\n",LOG(0));
    while(1){
        //ユーザーからの入力を処理
        buflen=sys_input(0,buf,LOG_BUFSIZE);
        if(buflen>0){
            /*
            char _buf[buflen+1];
            strncpy(_buf,buf,buflen);
            _buf[buflen]='\0';
            char _cbuf[context.w+1];
            strncpy(_cbuf,context.line,context.w);
            _cbuf[context.w]='\0';
            sys_printf("shell:(context.w=%x,cbuf:%s,buf:%s)\n",context.w,_cbuf,_buf);
            */

            int i=0;
            while(i<buflen&&buf[i]!='\n')i++;
            if(context.w+i<LOG_BUFSIZE){
                if(i<buflen){
                    char *cmd;
                    unsigned int cmdlen;
                    
                    //入力された文字列のうち、最初の改行までの部分を処理
                    if(context.w==0){
                        cmd=buf;
                        cmdlen=i;
                    }
                    else{
                        strncpy(&context.line[context.w],buf,i);
                        cmd=context.line;
                        cmdlen=context.w+i;
                    }
                    parse_userinput(cmd,cmdlen);
                    context.w=0;

                    //改行以降を処理
                    i++;
                    int restlen=buflen-i;
                    while(restlen>0){
                        cmd=&buf[i];
                        i=0;
                        while(i<restlen&&cmd[i]!='\n')i++;
                        if(i==restlen){
                            strncpy(context.line,cmd,i);
                            context.w=i;
                            break;
                        }
                        parse_userinput(cmd,i);
                        i++;
                        restlen-=i;
                    }
                }
                else {
                    //contextに追記
                    strncpy(&context.line[context.w],buf,buflen);
                    context.w+=buflen;
                }
            }
            else{
                sys_puts_constant("shell:too long command\n");
            }
        }

        //プログラムからの入力を処理
        for(int tid=1;tid<MAXPROCESS;tid++){
            if(TERMINAL[tid].tag[0]!='\0'){
                #ifndef NATIVE_MODE
                //MRAISE(IN,0,BUF,LOG_BUFSIZE,TERMINAL[tid].out)
                asm volatile("mv a4,%0"::"r"(TERMINAL[tid].out));
                asm volatile("mv a2,%0"::"r"(buf));
                asm volatile("li a0,2");//IN
                asm volatile("li a1,0");//NONBLOCKING
                asm volatile("li a3,0x3ff");//LOG_BUFSIZE
                MRAISE();
                asm volatile("mv %0,a0":"=r"(buflen));
                #endif
                if(buflen>0){
                    if(tid==context.current_terminalid)sys_puts(buf,buflen);
                    write_log(LOG(tid),buf,buflen,'\0');
                }
            }
        }
    }
}