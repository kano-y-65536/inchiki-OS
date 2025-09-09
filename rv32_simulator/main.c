#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "hw.h"
#include "step_run.h"
#include "uart_buf.h"

#define FILE_COUNT   4
#define ENTRY_POINT 0x0
#define BUFSIZE 1024

unsigned int PC;
unsigned int reg[32];
unsigned char *mem;
unsigned char timer;
unsigned char PC_flag;

CSR csr;
GPIO gpio;
SYSCTRL sysctrl;
UART uart[2];
struct uart_buf_st uart_buf[2];

pthread_mutex_t mutex_ub,mutex_em;
pthread_cond_t cond_em;

unsigned char Endflag=0;  //ループの終了フラグ
unsigned char PauseFlag=0;//エミュレータの一時停止フラグ
int           Step=-1;     //実行する命令数、-1で制限なし
unsigned int  BreakPoint=0xffffffff;//ブレークポイントの物理アドレス
unsigned char DebugLevel=3;

void EndSignal(int sig){
    Endflag=1;
}

void emulator(){
    unsigned int run_result=0;
    while(Endflag==0){
        if(PauseFlag){
            printf("emulator paused\n");
            pthread_mutex_lock(&mutex_em);
            pthread_cond_wait(&cond_em,&mutex_em);
            pthread_mutex_unlock(&mutex_em);
        }
        if(run_result==1){
            //UART割り込みは使わないと仮定、タイマー割り込みのみ
            if((csr.mip&0x80)&&(csr.mstatus&0x8)){
                //タイマー割り込みまで時間を飛ばす
                timer=0;
                sysctrl.mtime=sysctrl.mtimecmp;
                trap(0x80000080,"timer interruption");
                run_result=0;
            }
            else{
                PauseFlag=1;
            }
        }
        else{
            //-----------命令の実行と制御処理----------------
            run_result=step_run();
            if(Step>0)Step--;
            if(Step==0||run_result==2){
                PauseFlag=1;
            } 
            if(((csr.mstatus&0x1)?(PC+csr.memoffset):PC)==BreakPoint){
            //if(PC==BreakPoint){
                PauseFlag=1;
            }
            //-----------命令の実行と制御処理----------------
            
            //----------------デバッグ----------------------
            //--------------デバッグ------------------------
        }
    }
}

/**
 *load_logs
 *base_name  : ファイル名ベース ("G__this_mem_m_" → "G__this_mem_m_0.log"～"G__this_mem_m_3.log")
 *戻り値: (fopen error)? -1:0
 */
int load_logs(unsigned char *mem,const char *base_name) {
    //各ログファイルを順次読み込み
    for (unsigned int idx = 0; idx < FILE_COUNT; idx++) {
        char fname[128];
        snprintf(fname, sizeof(fname), "%s%u.log", base_name, idx);
        FILE *fp = fopen(fname, "r");
        if (!fp) {
            fprintf(stderr, "Cannot open %s\n", fname);
            return -1;
        }
        char line[128];
        while (fgets(line, sizeof(line), fp)) {
            //コメント行(///)はスキップ
            if (strncmp(line, "///", 3) == 0)
                continue;
            //データ行"@XXXX YY"を抽出
            char addr_s[5] = {0}, data_s[3] = {0};
            if (sscanf(line, "@%4s %2s", addr_s, data_s) != 2)
                continue;
            // 4桁／2桁が正しい16進かチェック
            int ok = 1;
            for (int i = 0; i < 4; i++)
                if (!isxdigit((unsigned char)addr_s[i])) { ok = 0; break; }
            for (int i = 0; i < 2; i++)
                if (!isxdigit((unsigned char)data_s[i])) { ok = 0; break; }
            if (!ok) continue;
            // 数値変換
            unsigned int addr = strtoul(addr_s, NULL, 16);
            unsigned int byte = strtoul(data_s, NULL, 16);
            // 範囲チェック＆書き込み
            if (addr < MEMORY_SIZE) {
                unsigned int offset = addr*4+idx;
                mem[offset] = (unsigned char)byte;
            }
        }
        fclose(fp);
    }
    return 0;
}

//前方一致
#define FMATCH(buf,s) (strncmp(buf,#s,sizeof(#s)-1)==0)
int main(){
    if((mem=malloc(MEMORY_SIZE))==NULL){
        printf("malloc error\n");
        exit(1);
    }

    //OSをメモリ上に配置して初期化
    if(load_logs(mem,"G__this_mem_m_")!=0){
        free(mem);
        exit(1);
    }

    //PCの初期化
    PC=ENTRY_POINT;
    //UARTの初期化
    uart[0].ctrl=0b01010;
    uart[1].ctrl=0b01010;
    uart_buf[0].buf=NULL;
    uart_buf[1].buf=NULL;

    printf("start emulator\n");
    pthread_t p;
    pthread_mutex_init(&mutex_ub,NULL);
    pthread_mutex_init(&mutex_em,NULL);
    pthread_cond_init(&cond_em,NULL);
    pthread_create(&p,NULL,emulator,NULL);

    signal(SIGTERM,EndSignal);
    signal(SIGINT,EndSignal);
    signal(SIGQUIT,EndSignal);
    signal(SIGPIPE,SIG_IGN);
    signal(SIGTTIN,SIG_IGN);
    signal(SIGTTOU,SIG_IGN);

    errno=0;
    char buf[BUFSIZE];
    int uid=0;
    while(Endflag==0){
        scanf("%[^\n]%*c",buf);
        //構文を確認
        if(FMATCH(buf,switch)){
            char *ptr=&buf[7];
            while(*ptr==' ')ptr++;
            if(*ptr=='0')uid=0;
            else if(*ptr=='1')uid=1;
            else printf("syntax error\n");
        }

        else if(FMATCH(buf,input)){
            char *ptr=&buf[6];
            while(*ptr==' ')ptr++;
            if(uart_buf[uid].buf==NULL/*uart_buf[uid] is empty*/){
                input_to_uart_buf(ptr,uid);
            }
            else{
                printf("uart_buf[%d] is not empty\n",uid);
            }
        }

        else if(FMATCH(buf,pause)){
            PauseFlag=!PauseFlag;
            pthread_mutex_lock(&mutex_em);
            pthread_cond_signal(&cond_em);
            pthread_mutex_unlock(&mutex_em);
        }
        else if(FMATCH(buf,step)){
            char *ptr=&buf[4];
            while(*ptr==' '){
                ptr++;
            }
            long num=strtol(ptr,NULL,16);
            if(errno!=0||num>__INT_MAX__){
                //引数なしのデフォルト
                if(Step<0)Step=1;
                else Step=-1;
            }
            else{
                Step=num;
            }
            if(PauseFlag){
                PauseFlag=0;
                pthread_mutex_lock(&mutex_em);
                pthread_cond_signal(&cond_em);
                pthread_mutex_unlock(&mutex_em);
            }
        }
        else if(FMATCH(buf,bp)){
            char *ptr=&buf[2];
            while(*ptr==' '){
                ptr++;
            }
            long num=strtol(ptr,NULL,16);
            if(errno!=0||num>__UINT32_MAX__||num<0){
                //引数なしのデフォルト
                BreakPoint=0xffffffff;
            }
            else{
                if(csr.mstatus&1)BreakPoint=num+csr.memoffset;
                else BreakPoint=num;
            }
        }

        else if(FMATCH(buf,debug)){
            if(buf[5]=='\0'){
                //デフォルト値
                DebugLevel=3;
            }
            else if('0'<=buf[6]&&buf[6]<='9'){
                DebugLevel=buf[6]-'0';
            }
            else printf("syntax error\n");
        }
        else if(strncmp(buf,"reg",3)==0){
            char *ptr=&buf[3];
            while(*ptr==' '){
                ptr++;
            }
            long num=strtol(ptr,NULL,10);
            if(errno==0&&0<=num&&num<32){
                printf("reg[%ld]:%08x\n",num,reg[num]);
            }
        }
        else if(strncmp(buf,"PC",2)==0){
            if(csr.mstatus&1)printf("PC:%08x(+%08x)\n",PC,csr.memoffset);
            else printf("PC:%08x\n",PC);
        }
        else if(strncmp(buf,"mem",3)==0){
            char *ptr=&buf[3];
            while(*ptr==' '){
                ptr++;
            }
            long num=strtol(ptr,NULL,16);
            if(errno==0&&0<=num&&num<MEMORY_SIZE){
                if(csr.mstatus&1)printf("mem[%08lx+%08x]:%08x (%c%c%c%c)\n",num,csr.memoffset,*((unsigned int*)&mem[num+csr.memoffset]),*((char*)&mem[num+csr.memoffset]),*((char*)&mem[num+csr.memoffset+1]),*((char*)&mem[num+csr.memoffset+2]),*((char*)&mem[num+csr.memoffset+3]));
                else printf("mem[%lx]:%08x (%c%c%c%c)\n",num,*((unsigned int*)&mem[num]),*((char*)&mem[num]),*((char*)&mem[num+1]),*((char*)&mem[num+2]),*((char*)&mem[num+3]));
            }
        }

        else if(strncmp(buf,"finish",6)==0){
            Endflag=1;
            Step=-1;
            PauseFlag=0;
            pthread_mutex_lock(&mutex_em);
            pthread_cond_signal(&cond_em);
            pthread_mutex_unlock(&mutex_em);
        }

        else if(buf[0]==':'){
            int len=strlen(buf);
            if(len<BUFSIZE-1){
                buf[len]='\n';
                buf[len+1]='\0';
            }
            str_to_uart_buf(&buf[1],uid);
        }
    }

    pthread_join(p,NULL);
    pthread_mutex_destroy(&mutex_ub);
    pthread_mutex_destroy(&mutex_em);
    pthread_cond_destroy(&cond_em);
    free(mem);
    printf("rv32_simulator finished\n");
    exit(0);
}