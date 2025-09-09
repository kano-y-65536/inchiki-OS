#define STRBUF_BUFSIZE 1023


int sys_input(unsigned int blocking,char *buf,unsigned int size);

#define sys_puts_constant(s) sys_puts(s,sizeof(s)-1)
int sys_puts(char *buf,int n);

typedef struct strbuf_st{
    unsigned int cur;
    char s[STRBUF_BUFSIZE];
}strbuf;

int sys_printf(const char *s, ...);

void sprintf(strbuf *sb,const char *s, ...);