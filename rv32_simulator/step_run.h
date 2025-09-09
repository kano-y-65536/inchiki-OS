int step_run();

void decode(unsigned int op,unsigned char *rs1,unsigned char *rs2,unsigned char *rd,unsigned int *imm,unsigned char *funct3,unsigned char *funct7);

//WFIで1を返し、他は0
int op_run(unsigned char opcode,unsigned char funct3, unsigned char funct7, unsigned char rs1,unsigned char rs2,unsigned char rd,unsigned int imm);

unsigned int mem_read(void *ptr,unsigned char funct3);

unsigned char mem_io_access(unsigned int laddr, unsigned int *paddr);

void mem_write(void *ptr,unsigned int wdata, unsigned char funct3);

int update_timer(unsigned char opcode);

void trap(unsigned int mcause,char *msg);

#define COMP 0x33
#define COMPI 0x13
#define LUI 0x37
#define AUIPC 0x17
#define LD 0x03
#define ST 0x23
#define JAL 0x6f
#define JALR 0x67
#define BR 0x63
#define ZICSR 0x73

//mem_io_accessの返り値
#define IO_MEMORY 0
#define IO_GPIO 1
#define IO_SYSCTRL 2
#define IO_UART 3
#define IO_MEM_FAULT 4

