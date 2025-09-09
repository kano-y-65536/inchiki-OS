#include "../rv_test/io.h"
#include "pcb.h"

GPIO* gpio = (GPIO* ) GPIO_ADDR;
UART* uart[2] = { (UART*)UART_0_ADDR, (UART*)UART_1_ADDR };

void init_io(void){
    uart[0]->ctrl = 1 | UART_PARAM;
    uart[1]->ctrl = 1 | UART_PARAM;
}

void putbyte(char ch)
{
	while (UART_TX_FULL(uart[0])) {} /// while (tx_full == 1);
	uart[0]->data = ch;
}

void putline(const char *s)
{
	char ch;
	while (ch = *s++)
		putbyte(ch);
}

void putnline(const char *s,int size)
{
    int i=0;
    while(s[i]!='\0'&&i<size)putbyte(s[i++]);
}

void putnum(unsigned val) {
    if (val >= 0 && val <= 9) { putbyte('0' + val); }
    else if (val >= 0xa && val <= 0xf) { putbyte('a' + val - 0xa); }
    else { putbyte('?'); }
}

void putdec(unsigned val) {
    if (val >= 10) { putdec(val / 10); }
    putnum(val % 10);
}

void _puthex(unsigned val, int len) {
    if (val >> 4) { _puthex(val >> 4, len - 1); }
    else {
        for (int i = 0; i < len - 1; i++) {
            putbyte('0');
        }
    }
    putnum(val & 0xf);
}

#define puthex(v)   _puthex(v, 8)

unsigned getbyte() {
    while (UART_RX_EMPTY(uart[0])) {} /// while (rx_empty == 1);
    return uart[0]->data;
}

unsigned getint() {
    unsigned val = getbyte();
    val |= getbyte() << 8;
    val |= getbyte() << 16;
    val |= getbyte() << 24;
    return val;
}

//------------------------------------------------------------------------------------------------------
extern void suspend_process();
extern void system_call();
extern void finish_process(char *err);
SYSCTRL* sysctrl = (SYSCTRL*) SYSCTRL_ADDR;

void mhandler(void *pc)
{
	unsigned mcause;
	asm volatile("csrr %[old], mcause" : [old] "=&r" (mcause) : );

	if (mcause >> 31) {	///	interrupt events : assume machine-mode only
		switch (mcause & 0xff) {
		case 0x7:
            /*sysctrl->mtimecmp = sysctrl->mtime + mtimer_interval;
            if (timer_interrupt_hook) {
                timer_interrupt_hook();
            }
            */
            suspend_process();
			break;
        /*
		case 0xb: 
			ext_intr_handler();
			break;
        */
		}
	}
	else {
        switch(mcause&0xff){
            case 0x08:
                //mraise
                system_call();
                break;
            case 0x10:
                //mem_fault
                finish_process("memory fault");
                break;
        }
        ///	exceptions events --> exception handlers not implemented
        // 例外処理の後、suspend_process又はfinish_processを呼び出す
	}
}

//int mtimer_interval = 0;//CLK_FREQ >> 4;

void init_mtimer(){
    sysctrl->mtimecmp = 0xffffffff;//割り込みが起きないように予め代入
    asm volatile("csrs mie, %[new]" : : [new] "r" (0x00000080));	///	set meie[7] : machine-external-interrupt-enable
	asm volatile("csrw mtvec, %[new]" : : [new] "r" (_mhandler));
}

void start_mtimer(int msec){
    sysctrl->mtimecmp = sysctrl->mtime + ((CLK_FREQ >> 4) / 1000) * msec;
    asm volatile("csrs mstatus, 0x0008" : : );	///	set mie[3]   : machine-interrupt-enable
}

//uart->in,out->uart
void hwio(struct pipe *in,struct pipe *out){
    if((!PIPE_FULL((*in)))&&(!UART_RX_EMPTY(uart[0]))){
        in->buf[in->widx]=uart[0]->data;//EMPTYでないことは上で確認済み
        in->widx++;
        if(in->widx==PIPE_BUFSIZE)in->widx=0;
    }
    if((!PIPE_EMPTY((*out)))&&(!UART_TX_FULL(uart[0]))){
        uart[0]->data=out->buf[out->ridx];//FULLでないことは確認済み
        out->ridx++;
        if(out->ridx==PIPE_BUFSIZE)out->ridx=0;
    }
}