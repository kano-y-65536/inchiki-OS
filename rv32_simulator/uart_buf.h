#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

struct uart_buf_st{
    int size;
    unsigned char *buf;
    int seek;
};

int input_to_uart_buf(char *fname,int uid);

int str_to_uart_buf(char *buf,int uid);

unsigned char read_uart_buf(int uid);