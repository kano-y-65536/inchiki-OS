#include <stdarg.h>
#include "sys_io.h"
#include <string.h>
#include <stdint.h>
#include "mraise.h"


//最大1023文字
//返り値は入力された文字数(エラーで-1)
int sys_input(unsigned int blocking,char *buf,unsigned int size){
    #ifndef NATIVE_MODE
	asm volatile("mv a3,a2");//size
	asm volatile("mv a2,a1");//buf
	asm volatile("mv a1,a0");//blocking
	asm volatile("li a0,0x2");//IN
	asm volatile("li a4,0x0");//stdin
    MRAISE();
    #endif
}

//最大1023文字
//出力が成功したら0、エラーで-1
int sys_puts(char *buf,int n){
    #ifndef NATIVE_MODE
	asm volatile("mv a2,a1");//n
	asm volatile("mv a1,a0");//buf
	asm volatile("li a0,0x3");//OUT
	asm volatile("li a3,0x1");//stdout
    MRAISE();
    #endif
}

//入力に成功すれば1、そうでなければ0
int strbuf_putc(strbuf *sb,char c){
    if(sb->cur<STRBUF_BUFSIZE){
		sb->s[sb->cur++]=c;
		return 1;
	}
	else return 0;
}

//完全に入力されれば1、そうでなければ0
int strbuf_puts(strbuf *sb,char *s){
	strncpy(&sb->s[sb->cur],s,STRBUF_BUFSIZE-sb->cur);
	int len=strlen(s);
	if(sb->cur+len<STRBUF_BUFSIZE){
		sb->cur+=len;
		return 1;
	}
	else {
		sb->cur=STRBUF_BUFSIZE;
		return 0;
	}
}

int puthex(unsigned long long num, char pad, int width,strbuf *sb)
{
	if (num >= 0x10) {
		if(puthex(num >> 4, pad, width - 1,sb)==0)return 0;
	} else {
		while (--width > 0&&strbuf_putc(sb,pad)){}
		if(sb->cur==STRBUF_BUFSIZE)return 0;
	}
	num &= 0xf;
	if (num < 0xa) {
		return strbuf_putc(sb,'0'+num);
	} else {
		return strbuf_putc(sb,'a'+num-0xa);
	}
}

int putdec(long long num, int sign, char pad, int width,strbuf *sb)
{
	if (num >= 10) {
		if(putdec(num / 10, sign, pad, width - 1,sb)==0)return 0;
	} else {
		while (--width > 0&&strbuf_putc(sb,pad)){}
		if (sign && pad == ' ')strbuf_putc(sb,'-');
	}
	return strbuf_putc(sb,'0'+(num%10));
}


//展開後の合計文字数は最大STRBUF_BUFSIZE
int sys_printf(const char *s, ...)
{
	int ret;
	va_list ap;
	int fmt = 0;
	int l = 0;
	int ll = 0;
	char pad = ' ';
	int width = 0;
	strbuf sb;
	memset(&sb.s,0,STRBUF_BUFSIZE);
	sb.cur=0;
	int fbflag=0;

	va_start(ap, s);

	for (; *s; s++) {
		if (fmt) {
			switch (*s) {
			case 'l':
				if (s[1] == 'l') {
					ll = 1;
					s++;
				} else {
					l = 1;
				}
				break;
			case 'p':
				l = 1;
				strbuf_putc(&sb,'0');
				strbuf_putc(&sb,'x');
				if(sb.cur==STRBUF_BUFSIZE){
					fbflag=1;break;
				}
				// fall thru
			case 'x': {
				long long num = l ? va_arg(ap, unsigned long) : (ll ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned int));
				if(puthex(num, pad, width,&sb)==0)fbflag=1;
				fmt = 0;
				break;
			}
			case 'd': {
				long long num = l ? va_arg(ap, long) : (ll ? va_arg(ap, long long) : va_arg(ap, int));
				int sign = 0;

				if (num < 0) {
					if (pad == '0'){
						if(strbuf_putc(&sb,'-')==0){
							fbflag=1;break;
						}
					}
					num = -num;
					sign = 1;
					width--;
				}

				//puthex(num,'0',0);
				//io_putch(' ');
				//puthex(sign,'0',0);
				//io_putch(' ');
				//io_putch(pad);
				//io_putch(' ');
				//puthex(width,'0',0);
				//io_putch(' ');

				if(putdec(num, sign, pad, width,&sb)==0)fbflag=1;
				fmt = 0;
				break;
			}

			case 's': {
				const char *s2 = va_arg(ap, const char *);

				if(strbuf_puts(&sb,s2)==0)fbflag=1;
				fmt = 0;
				break;
			}
			case 'c':
				if(strbuf_putc(&sb,(char)va_arg(ap, int))==0)fbflag=1;
				fmt = 0;
				break;
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				width = width * 10 + *s - '0';
				break;
			}
		} else if (*s == '%') {
			fmt = 1;
			l = 0;
			ll = 0;
			pad = ' ';
			width = 0;
			if (s[1] == '0') {
				pad = '0';
				s++;
			}
		} else {
			if(strbuf_putc(&sb,*s)==0)fbflag=1;
		}
		if(fbflag)break;
	}
	va_end(ap);
	return sys_puts(sb.s,sb.cur);
}


//展開後の合計文字数は最大STRBUF_BUFSIZE
void sprintf(strbuf *sb,const char *s, ...)
{
	int ret;
	va_list ap;
	int fmt = 0;
	int l = 0;
	int ll = 0;
	char pad = ' ';
	int width = 0;
	memset(&sb->s,0,STRBUF_BUFSIZE);
	sb->cur=0;
	int fbflag=0;

	va_start(ap, s);

	for (; *s; s++) {
		if (fmt) {
			switch (*s) {
			case 'l':
				if (s[1] == 'l') {
					ll = 1;
					s++;
				} else {
					l = 1;
				}
				break;
			case 'p':
				l = 1;
				strbuf_putc(sb,'0');
				strbuf_putc(sb,'x');
				if(sb->cur==STRBUF_BUFSIZE){
					fbflag=1;break;
				}
				// fall thru
			case 'x': {
				long long num = l ? va_arg(ap, unsigned long) : (ll ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned int));
				if(puthex(num, pad, width,sb)==0)fbflag=1;
				fmt = 0;
				break;
			}
			case 'd': {
				long long num = l ? va_arg(ap, long) : (ll ? va_arg(ap, long long) : va_arg(ap, int));
				int sign = 0;

				if (num < 0) {
					if (pad == '0'){
						if(strbuf_putc(sb,'-')==0){
							fbflag=1;break;
						}
					}
					num = -num;
					sign = 1;
					width--;
				}

				//puthex(num,'0',0);
				//io_putch(' ');
				//puthex(sign,'0',0);
				//io_putch(' ');
				//io_putch(pad);
				//io_putch(' ');
				//puthex(width,'0',0);
				//io_putch(' ');

				if(putdec(num, sign, pad, width,sb)==0)fbflag=1;
				fmt = 0;
				break;
			}

			case 's': {
				const char *s2 = va_arg(ap, const char *);

				if(strbuf_puts(sb,s2)==0)fbflag=1;
				fmt = 0;
				break;
			}
			case 'c':
				if(strbuf_putc(sb,(char)va_arg(ap, int))==0)fbflag=1;
				fmt = 0;
				break;
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				width = width * 10 + *s - '0';
				break;
			}
		} else if (*s == '%') {
			fmt = 1;
			l = 0;
			ll = 0;
			pad = ' ';
			width = 0;
			if (s[1] == '0') {
				pad = '0';
				s++;
			}
		} else {
			if(strbuf_putc(sb,*s)==0)fbflag=1;
		}
		if(fbflag)break;
	}
	va_end(ap);
}

