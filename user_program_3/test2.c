#include "sys_io.h"

int main(){
    char buf[64];
    int len;
    while(1){
        len=sys_input(1,buf,64);
        if(len>0){
            sys_puts(buf,len);
            sys_puts(buf,len);
        }
    }
}