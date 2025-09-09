#include "uart_buf.h"
#include "hw.h"
#include "debug.h"
#include <string.h>

extern UART uart[2];
extern struct uart_buf_st uart_buf[2];
extern pthread_mutex_t mutex_ub;

int new_uart_buf(struct uart_buf_st *ub,FILE *fp,int fd){
    struct stat stbuf;
    if (fstat(fd, &stbuf) == -1){
        printf("fstat error\n");
        return -1;
    }
    
    ub->size=stbuf.st_size;
    if((ub->buf=(unsigned char*)malloc(stbuf.st_size))==NULL){
        printf("malloc error\n");
        return -1;
    }
    ub->seek=0;
    
    fseek(fp,0,SEEK_SET);
    fread(ub->buf,1,stbuf.st_size,fp);
    return 0;
}

int input_to_uart_buf(char *fname,int uid){
    FILE *fp;
    int fd;
    struct uart_buf_st ub;
    if((fp=fopen(fname,"rb"))==NULL){
        printf("file not open\n");
        return -1;
    }
    if((fd=open(fname,O_RDONLY))==-1){
        printf("file not open\n");
        fclose(fp);
        return -1;
    }

    if(new_uart_buf(&ub,fp,fd)!=0){
        fclose(fp);
        close(fd);
        return -1;
    }

    pthread_mutex_lock(&mutex_ub);
    uart_buf[uid]=ub;
    uart[uid].ctrl&=(~0x8);//RX_EMPTY=0
    pthread_mutex_unlock(&mutex_ub);
    DEBUG_OUT(printf("input \"%s\" to uart[%d]\n",fname,uid),3);

    fclose(fp);
    close(fd);
    return 0;
}

int str_to_uart_buf(char *buf,int uid){
    struct uart_buf_st ub;
    int size=strlen(buf);
    ub.size=size;
    if((ub.buf=malloc(size))==NULL){
        printf("malloc error\n");
        return -1;
    }
    ub.seek=0;
    strncpy(ub.buf,buf,size);

    pthread_mutex_lock(&mutex_ub);
    uart_buf[uid]=ub;
    uart[uid].ctrl&=(~0x8);//RX_EMPTY=0
    pthread_mutex_unlock(&mutex_ub);
    return 0;
}

unsigned char read_uart_buf(int uid){
    pthread_mutex_lock(&mutex_ub);
    unsigned char data=uart_buf[uid].buf[uart_buf[uid].seek];
    uart_buf[uid].seek++;
    if(uart_buf[uid].seek==uart_buf[uid].size){
        uart[uid].ctrl=uart[uid].ctrl|0x8;//RX_EMPTY=1
        free(uart_buf[uid].buf);
        uart_buf[uid].buf=NULL;
    }
    pthread_mutex_unlock(&mutex_ub);
    return data;
}