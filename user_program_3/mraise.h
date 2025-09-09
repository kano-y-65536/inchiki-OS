#define MRAISE() asm volatile(".word 0x30300073");

//正常時はNULLを返す,main関数から任意の値を返して終了した場合もexit(NULL)と同様に処理される
void sys_exit(char *msg);