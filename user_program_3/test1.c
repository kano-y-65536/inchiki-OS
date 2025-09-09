#include "sys_io.h"

int main(){
    char buf[64];
    int len;
    while(1){
        len=sys_input(1,buf,62);
        if(len>0){
            for(int i=0;i<len;i++){
                if('a'<=buf[i]&&buf[i]<='z'){
                    buf[i]+='A'-'a';
                }
            }
            buf[len]='\n';
            buf[len+1]='\0'; 
            sys_puts(buf,len+1);
        }
    }
}