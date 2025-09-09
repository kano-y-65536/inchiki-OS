#define MAXPROCESS 3
#define LOG_BUFSIZE 1023 //pipe構造体のバッファは最大1023文字まで書き込み可
#define NAMEBUFSIZE 64

//コマンドの文字列の長さを定義
#define DEF_CMD_LEN(cmd) const int CMDLEN=sizeof(#cmd)-1;

//前方一致
#define FMATCH(buf,constant) (strncmp(buf,#constant,sizeof(#constant)-1)==0)
//改行直前までの文字列bufに対し、bufをスペースで区切った最初の文字列がcmdと一致すれば_cmd(buf,n)を呼び出す
#define CALL_BACK(buf,cmd,n) else if(sizeof(#cmd)-1<=n&&FMATCH(buf,cmd)&&(n==sizeof(#cmd)-1||buf[sizeof(#cmd)-1]==' ')){\
    _##cmd(buf,n);\
    }

struct program{
    char name[NAMEBUFSIZE];//未使用時name[0]='\0'
    unsigned int tid;//未起動時0
    unsigned int status_before_pausing;//一時停止されていない場合はSTOPPED
};

struct log{
    unsigned int w;
    unsigned char full;
    char buf[LOG_BUFSIZE];
};

struct terminal{
    char tag[NAMEBUFSIZE];//未使用時tag[0]='\0'
    unsigned int in,out;
    struct log log;
};

struct context{
    unsigned int current_terminalid;
    char line[LOG_BUFSIZE];
    unsigned int w;
};