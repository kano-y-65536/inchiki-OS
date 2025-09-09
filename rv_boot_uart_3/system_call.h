//a0コード
#define FINISH_PROCESS 0
#define PPC 1
#define IN 2
#define OUT 3
#define NEW_PROCESS 4

//PPCの操作コード(a1)
#define PPC_MAKE_PROCESS 0 //プロセス生成 ->a0:pid(エラーで-1)
#define PPC_DELETE_PROCESS 1 //プロセス削除 a2:pid->a0:可否(0,-1) 入力パイプも自動的に削除される
#define PPC_GET_PROCESSSTATUS 2 //プロセス状態の取得 a2:pid->a0:プロセスの状態(エラーで-1)
#define PPC_SET_PROCESSSTATUS 3 //プロセス状態の設定 a2:pid,a3:状態値->a0:可否(0,-1)
#define PPC_GET_STDIN 4 //標準入力の取得 a2:pid->a0:stdinのパイプID(エラーで-1)
#define PPC_SET_STDIN 5 //標準入力の設定 a2:pid,a3:stdinのパイプID->a0:可否(0,-1) パイプのpid設定も更新される
#define PPC_GET_STDOUT 6 //標準出力の取得 a2:pid->a0:stdoutのパイプID(エラーで-1)
#define PPC_SET_STDOUT 7 //標準出力の設定 a2:pid,a3:stdoutのパイプID->a0:可否(0,-1)
#define PPC_LOAD_PROGRAM 8 //プログラムのロード a2:pid->a0:可否(0,-1)

#define PPC_MAKE_PIPE 16    //パイプ生成 ->a0:パイプID(エラーで-1) pidは自動的に設定される
#define PPC_DELETE_PIPE 17    //パイプ削除　a2:パイプID->a0:可否(0,-1)

void system_call();

int PPC_make_process();
int PPC_delete_process(unsigned int tpid);
int PPC_get_processstatus(unsigned int tpid);
int PPC_set_processstatus(unsigned int tpid,unsigned int status);
int PPC_get_stdin(unsigned int tpid);
int PPC_set_stdin(unsigned int tpid,unsigned int pipeid);
int PPC_get_stdout(unsigned int tpid);
int PPC_set_stdout(unsigned int tpid,unsigned int pipeid);
int PPC_load_program(unsigned int tpid);

int PPC_make_pipe();
int PPC_delete_pipe(unsigned int pipeid);

struct pipe *pipeid2ptr(unsigned int pipeid);
int ptr2pipeid(struct pipe *ptr);
void input(pcb *ptr);