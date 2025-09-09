typedef struct{
    unsigned int sscratch,memoffset,memsize,mstatus, mie, mtvec, mepc, mcause, mtval, mip, mcycle, mcycleh, minstret, minstreth;
}CSR;

#define MEMORY_SIZE     0x40000


#define UART_0_ADDR		0x10000000
#define UART_1_ADDR		0x10000040
#define GPIO_ADDR		0x10000080
#define SYSCTRL_ADDR	0x10001000

typedef  struct ST_GPIO {	///	0x10000080
	unsigned int data;			///	input [15:0], output[31:0]
	unsigned int dout7SEG[2];	///	output [63:0]
	unsigned short doutLED;		///	output [15:0]
} GPIO;

typedef struct ST_SYSCTRL {	///	0x10001000
	unsigned int irq_pending;           /// 内部レジスタ : 32-bit data   
	//unsigned int irq_ctrl;			///	0x10001000 : 32-bit data (read/write)
	unsigned int irq_enable;			///	0x10001008 : 32-bit data (read/write)
	unsigned long long mtime;			///	0x10001010 : 64-bit data (read/write) 
	unsigned long long mtimecmp;		///	0x10001018 : 64-bit data (read/write)
} SYSCTRL;

typedef struct ST_UART {	///	0x10000000, 0x10000040
	char data;				///	0x10000000, 0x10000040 : 8-bit data (read/write)
							/// 3-byte padding due to data alignment
	unsigned ctrl;			///	0x10000004, 0x10000044 : 32-bit data (read/write)
} UART;