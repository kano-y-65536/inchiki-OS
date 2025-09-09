#include <stdio.h>
#include "step_run.h"
#include "hw.h"
#include "uart_buf.h"
#include <stdint.h>
#include "debug.h"

extern unsigned int PC;
extern unsigned int reg[32];
extern unsigned char *mem;
extern CSR csr;
extern GPIO gpio;
extern SYSCTRL sysctrl;
extern UART uart[2];
extern unsigned char timer;
extern unsigned char PC_flag;//PC未更新で0、更新済みで1
extern struct uart_buf_st uart_buf[2];

//正常に動作 -> 0
//WFI       -> 1
//未定義動作 -> 2
int step_run(){
    unsigned int paddr;
    unsigned char mem_io=mem_io_access(PC,&paddr);
    if(mem_io==IO_MEM_FAULT){
        trap(0x10,"mem_fault");
        return 0;
    }
    if(mem_io!=IO_MEMORY){
        printf("PC:%08x invalid PC\n",PC);
        return 2;
    }

    unsigned int *ptr=(unsigned int *)(mem+paddr);
    unsigned int op = *ptr,imm;
    unsigned char opcode=op&0x7f,rs1,rs2,rd,funct3,funct7;
    PC_flag=1;
    decode(op,&rs1,&rs2,&rd,&imm,&funct3,&funct7);


    //DEBUG
    /*
    unsigned int laddr=reg[rs1]+imm;
    #define pid 0x4b18
    #define PIPE 0x22a0
    #define pipesize 0x40c
    if((opcode==ST)&&(!(csr.mstatus&1))&&PIPE<=laddr&&laddr<PIPE+pipesize*5){
        unsigned int goffset=laddr-PIPE;
        unsigned int index=goffset/pipesize;
        unsigned int loffset=goffset%pipesize;
        printf("PIPE access : pid:%d : PC:%08x : laddr=%08x : PIPE[%d].",mem[pid],PC,laddr,index);
        switch(loffset){
            case 0x0:
            case 0x4:
            case 0x408:
                switch(loffset){
                    case 0x0:
                        printf("ridx");
                        break;
                    case 0x4:  
                        printf("widx");
                        break;
                    case 0x408:
                        printf("pid");
                        break;
                }
                printf(" : %d -> %d\n",*((unsigned int*)&mem[laddr]),reg[rs2]);
                break;
            default:
                char c1=*((char*)&mem[laddr]),c2=*((char*)&reg[rs2]);
                if(c1<' '||'~'<c1)c1=' ';
                if(c2<' '||'~'<c2)c2=' ';
                printf("buf[%x] : %c -> %c\n",loffset-8,c1,c2);
                break;
        }
    }
    */


    int run_result=op_run(opcode,funct3,funct7,rs1,rs2,rd,imm);

    reg[0]=0;
    if(update_timer(opcode))trap(0x80000007,"timer interruption");

    //--------------------DEBUG--------------------


    DEBUG_OUT({
        printf("PC:%08x op:%08x(",PC,op);
        switch(opcode){
            case COMP:
                printf("COMP");
                break;
            case COMPI:
                printf("COMPI");
                break;
            case LUI:
                printf("LUI");
                break;
            case AUIPC:
                printf("AUIPC");
                break;
            case LD:
                printf("LD");
                break;
            case ST:
                printf("ST");
                break;
            case JAL:
                printf("JAL");
                break;
            case JALR:
                printf("JALR");
                break;
            case BR:
                printf("BR");
                break;
            case ZICSR:
                printf("ZICSR");
                break;
        }
        printf(") rs1:%d(%x) rs2:%d(%x) rd:%d(%x) imm:%x\n",rs1,reg[rs1],rs2,reg[rs2],rd,reg[rd],imm);
    },1)
    
    
    //--------------------DEBUG--------------------

    if(PC_flag)PC=PC+4;
    fflush(stdout);
    return run_result;
}

//mieの確認までは行ってから呼び出す
void trap(unsigned int mcause,char *msg){
    if(csr.mstatus&0x8){
        csr.mcause=mcause;
        csr.mtval=0;
        csr.mstatus=0x1800|((csr.mstatus&0x8)<<4)|((csr.mstatus&0x1)<<1);
        csr.mepc=PC+4;//verilogではPCを代入しているが、エミュレータではPC更新が後のためPC+4を代入している
        timer++;
        PC=csr.mtvec;
        PC_flag=0;
        DEBUG_OUT(printf("PC:%08x %s\n",csr.mepc-4,msg),2);
    }
}

//csrアドレスをポインタへ変換
unsigned int *csraddr_to_ptr(unsigned int addr){
    switch(addr){
        case 0x100:
            return &csr.sscratch;
        case 0x200:
            return &csr.memoffset;
        case 0x201:
            return &csr.memsize;
        case 0x300:
            return &csr.mstatus;
        case 0x304:
            return &csr.mie;
        case 0x305:
            return &csr.mtvec;
        case 0x341:
            return &csr.mepc;
        case 0x342:
            return &csr.mcause;
        case 0x344:
            return &csr.mip;
        case 0xc00:
            return &csr.mcycle;
        case 0xc01:
            return (unsigned int*)&sysctrl.mtime;
        case 0xc02:
            return &csr.minstret;
        case 0xc80:
            return &csr.mcycleh;
        case 0xc81:
            return ((unsigned int*)&sysctrl.mtime)+4;
        case 0xc82:
            return &csr.minstreth;
        case 0xb00:
            return &csr.mcycle;
        case 0xb02:
            return &csr.minstret;
        case 0xb80:
            return &csr.mcycleh;
        case 0xb82:
            return &csr.minstreth;
        default:
            return NULL;
    }
}

void csr_write(unsigned int addr,unsigned int wdata){
    switch(addr){
        case 0x100:
        case 0x200:
        case 0x201:
        case 0x341:
        case 0x342:
        case 0x343:
            *(csraddr_to_ptr(addr))=wdata;
            break;
        case 0x300:
            csr.mstatus=wdata&0b00000000000000000001100010001010;
            break;
        case 0x304:
            csr.mie=wdata&0b00000000000000000000100010001000;
            break;
        case 0x305:
            csr.mtvec=wdata&0b11111111111111111111111111111100;
            break;
        default:
            //書き込み不可
            printf("PC:%08x invalid CSR address\n",PC);
            break;
    }
}

int op_run(unsigned char opcode,unsigned char funct3, unsigned char funct7, unsigned char rs1,unsigned char rs2,unsigned char rd,unsigned int imm){
    switch(opcode){
        case COMP:
            if(funct7==1){
                //M命令
                int *srs1=(int*)&reg[rs1],*srs2=(int*)&reg[rs2],*srd=(int*)&reg[rd];
                long long mul;
                unsigned long long umul;
                switch(funct3){
                    case 0b000://MUL
                        mul=(*srs1)*(*srs2);
                        *srd=mul&0xffffffff;//下位32bit
                        break;
                    case 0b001://MULH
                        mul=(*srs1)*(*srs2);
                        *srd=mul>>32;//上位32bit
                        break;
                    case 0b010://MULHSU
                        mul=(*srs1)*reg[rs2];
                        *srd=mul>>32;//上位32bit
                        break;
                    case 0b011://MULHU
                        umul=reg[rs1]*reg[rs2];
                        reg[rd]=umul>>32;
                        break;
                    
                    case 0b100://DIV
                        *srd=(*srs1)/(*srs2);
                        break;
                    case 0b101://DIVU
                        reg[rd]=reg[rs1]/reg[rs2];
                        break;
                    case 0b110://REM
                        *srd=(*srs1)%(*srs2);
                        break;
                    case 0b111://REMU
                        reg[rd]=reg[rs1]%reg[rs2];
                        break;
                }
                break;
            }
        case COMPI:
            unsigned int operand2=reg[rs2]|imm;
            switch(funct3){
                case 0b000:
                    if(opcode==COMP&&funct7!=0)reg[rd]=reg[rs1]-operand2;//SUB
                    else reg[rd]=reg[rs1]+operand2;//ADD
                    break;
                case 0b010:
                    //SLT
                    int *srs1=(int *)&reg[rs1];
                    int *soperand2=(int *)&operand2;
                    reg[rd]=*srs1<*soperand2;
                    break;
                case 0b011:
                    //SLTU
                    reg[rd]=reg[rs1]<operand2;
                    break;
                case 0b111:
                    reg[rd]=reg[rs1]&operand2;
                    break;
                case 0b110:
                    reg[rd]=reg[rs1]|operand2;
                    break;
                case 0b100:
                    reg[rd]=reg[rs1]^operand2;
                    break;
                case 0b001:
                    reg[rd]=reg[rs1]<<operand2;
                    break;
                case 0b101:
                    if((imm&0x400||funct7&0x20)&&reg[rs1]&0x80000000)reg[rd]=reg[rs1]>>operand2|0xffffffff<<(32-operand2);//1埋め
                    else reg[rd]=reg[rs1]>>operand2;//0埋め
                    break;
                default:
                    printf("PC:%08x invalid operation\n",PC);
                    return 2;
                    break;
            }
            break;
        case LUI:
            reg[rd]=imm;
            break;
        case AUIPC:
            reg[rd]=imm+PC;
            break;
        case LD:
        case ST:
            unsigned int paddr;
            switch(mem_io_access(reg[rs1]+imm,&paddr)){
                case IO_MEMORY:
                    if(opcode==LD)reg[rd]=mem_read((void*)(&mem[paddr]),funct3);
                    else mem_write((void*)(&mem[paddr]),reg[rs2],funct3);
                    break;

                case IO_GPIO:
                    //OSでは使用しないため省略
                    break;

                case IO_SYSCTRL:
                    switch(paddr){
                        case SYSCTRL_ADDR+0x00:
                            //irq_ctrl
                            if(opcode==LD){
                                unsigned int irq_ctrl=sysctrl.irq_pending&sysctrl.irq_enable;
                                reg[rd]=mem_read((void*)&irq_ctrl,funct3);
                            }
                            else sysctrl.irq_pending &= reg[rs2];
                            break;
                        case SYSCTRL_ADDR+0x08:
                            //irq_enable
                            if(opcode==LD)reg[rd]=mem_read((void*)&sysctrl.irq_enable,funct3);
                            else sysctrl.irq_enable=reg[rs2];
                            break;
                        case SYSCTRL_ADDR+0x10:
                            //mtime_l
                            if(opcode==LD)reg[rd]=mem_read((void*)(&sysctrl.mtime),funct3);
                            break;
                        case SYSCTRL_ADDR+0x14:
                            //mtime_h
                            if(opcode==LD)reg[rd]=mem_read((void*)(&sysctrl.mtime+4),funct3);
                            break;
                        case SYSCTRL_ADDR+0x18:
                            //mtimecmp_l
                            if(opcode==LD)reg[rd]=mem_read((void*)(&sysctrl.mtimecmp),funct3);
                            else mem_write((void*)(&sysctrl.mtimecmp),reg[rs2],funct3);
                            break;
                        case SYSCTRL_ADDR+0x1c:
                            //mtimecmp_h
                            if(opcode==LD)reg[rd]=mem_read((void*)(&sysctrl.mtimecmp+4),funct3);
                            else mem_write((void*)(&sysctrl.mtimecmp+4),reg[rs2],funct3);
                            break;
                    }
                    break;

                case IO_UART:
                    switch(paddr){
                        case UART_0_ADDR:
                            if(opcode==LD){
                                if(uart_buf[0].buf!=NULL)reg[rd]=read_uart_buf(0);
                                else{
                                    printf("PC:%08x read UART[0](EMPTY)",PC);
                                }
                            }
                            else{
                                //UARTからの出力を表示
                                DEBUG_OUT(printf("PC:%08x UART[0]:%02x ",PC,reg[rs2]&0xff),2);printf("%c",reg[rs2]&0xff);DEBUG_OUT(printf("\n"),2);
                            }
                            break;
                        case UART_0_ADDR+4:
                            if(opcode==LD)reg[rd]=mem_read((void*)&uart[0].ctrl,funct3);
                            //else mem_write((void*)&uart[0].ctrl,reg[rs2],funct3);
                            //uart.ctrlへは書き込み不可にする
                            break;
                        case UART_1_ADDR:
                            if(opcode==LD){
                                if(uart_buf[1].buf!=NULL)reg[rd]=read_uart_buf(1);
                                else{
                                    printf("PC:%08x read UART[1](EMPTY)",PC);
                                }
                            }
                            else{
                                //UARTからの出力を表示
                                DEBUG_OUT(printf("PC:%08x UART[1]:%02x ",PC,reg[rs2]&0xff),2);printf("%c",reg[rs2]&0xff);DEBUG_OUT(printf("\n"),2);
                            }
                            break;
                        case UART_1_ADDR+4:
                            if(opcode==LD)reg[rd]=mem_read((void*)&uart[1].ctrl,funct3);
                            //else mem_write((void*)&uart[1].ctrl,reg[rs2],funct3);
                            //uart.ctrlへは書き込み不可にする
                            break;
                    }
                    break;

                case IO_MEM_FAULT:
                    trap(0x10,"mem_fault");
                    break;
            }
            break;
        case JAL:
            DEBUG_OUT(printf("JAL %08x->%08x\n",PC,PC+imm),1);
            reg[rd]=PC+4;
            PC=PC+imm;
            PC_flag=0;
            break;
        case JALR:
            DEBUG_OUT(printf("JALR %08x->%08x\n",PC,reg[rs1]+(imm&(~0x1))),1);
            reg[rd]=PC+4;
            PC=reg[rs1]+(imm&(~0x1));
            PC_flag=0;
            break;
        case BR:
            switch(funct3){
                case 0b000:
                    //BEQ
                    if(reg[rs1]==reg[rs2]){
                        DEBUG_OUT(printf("BEQ %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
                case 0b001:
                    //BNE
                    if(reg[rs1]!=reg[rs2]){
                        DEBUG_OUT(printf("BNE %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
                case 0b100:
                    //BLT
                    if((signed int)reg[rs1]<(signed int)reg[rs2]){
                        DEBUG_OUT(printf("BLT %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
                case 0b110:
                    //BLTU
                    if(reg[rs1]<reg[rs2]){
                        DEBUG_OUT(printf("BLTU %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
                case 0b101:
                    //BGE
                    if((signed int)reg[rs1]>=(signed int)reg[rs2]){
                        DEBUG_OUT(printf("BGE %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
                case 0b111:
                    //BGEU
                    if(reg[rs1]>=reg[rs2]){
                        DEBUG_OUT(printf("BGE %08x->%08x\n",PC,PC+imm),1);
                        PC=PC+imm;
                        PC_flag=0;
                    }
                    break;
            }
            break;
        case ZICSR:
            unsigned int *csr_data_ptr=csraddr_to_ptr(imm);
            unsigned int csr_data;
            if(csr_data_ptr!=NULL){
                csr_data=*csr_data_ptr;
            }
            else if(funct3!=0b000){
                printf("PC:%08x invalid csr address\n",PC);
                return 2;
            }

            switch(funct3){
                case 0b001:
                    //CSRRW
                    csr_write(imm,reg[rs1]);
                    reg[rd]=csr_data;
                    break;
                case 0b010:
                    //CSRRS
                    csr_write(imm,reg[rs1]|*csr_data_ptr);
                    reg[rd]=csr_data;
                    break;
                case 0b011:
                    //CSRRC
                    csr_write(imm,*csr_data_ptr&(~reg[rs1]));
                    reg[rd]=csr_data;
                    break;
                case 0b101:
                    //CSRRWI
                    csr_write(imm,rs1);
                    reg[rd]=csr_data;
                    break;
                case 0b110:
                    //CSRRSI
                    csr_write(imm,*csr_data_ptr|rs1);
                    reg[rd]=csr_data;
                    break;
                case 0b111:
                    //CSRRCI
                    csr_write(imm,*csr_data_ptr&(~rs1));
                    reg[rd]=csr_data;
                    break;
                case 0b000:
                    if(rs1==0&&rd==0)switch(imm){
                        case 0x302:
                            //MRET
                            DEBUG_OUT(printf("PC:%08x MRET MEPC:%08x\n",PC,csr.mepc),2);
                            PC=csr.mepc;
                            PC_flag=0;
                            csr.mstatus=(csr.mstatus&(~0b11))|(csr.mstatus>>1&0b1);
                            break;
                        case 0x303:
                            //MRAISE
                            trap(0x8,"MRAISE");
                            break;
                        case 0x105:
                            //WFI
                            printf("PC:%08x WFI\n",PC);
                            return 1;
                    }
                    else {
                        printf("PC:%08x invalid csr address\n",PC);
                        return 2;
                    }
                    break;
                break;
            }
            break;
    }
    return 0;
}

// デコード関数
void decode(unsigned int op, unsigned char *rs1, unsigned char *rs2,
           unsigned char *rd, unsigned int *imm,
           unsigned char *funct3, unsigned char *funct7)
{
   uint8_t opcode = op & 0x7F;
   *funct3 = (op >> 12) & 0x7;
   *funct7 = (op >> 25) & 0x7F;

   *rs1 = *rs2 = *rd = 0;
   *imm = 0;

   switch (opcode) {
       case COMPI: case LD: case JALR: case ZICSR: { // I-type
           *rd  = (op >> 7)  & 0x1F;
           *rs1 = (op >> 15) & 0x1F;
           int32_t imm12 = (int32_t)op >> 20; // 符号拡張
           *imm = (unsigned int)imm12;
           break;
       }
       case ST: { // S-type
           *rs1 = (op >> 15) & 0x1F;
           *rs2 = (op >> 20) & 0x1F;
           uint32_t imm11_5 = (op >> 25) & 0x7F;
           uint32_t imm4_0  = (op >> 7) & 0x1F;
           int32_t simm = (imm11_5 << 5) | imm4_0;
           if (simm & 0x800) simm |= 0xFFFFF000; // 符号拡張
           *imm = (unsigned int)simm;
           break;
       }
       case BR: { // B-type
           *rs1 = (op >> 15) & 0x1F;
           *rs2 = (op >> 20) & 0x1F;
           uint32_t bit12    = (op >> 31) & 0x1;
           uint32_t bit11    = (op >> 7)  & 0x1;
           uint32_t bits10_5 = (op >> 25) & 0x3F;
           uint32_t bits4_1  = (op >> 8)  & 0xF;
           int32_t simm = (bit12 << 12) | (bit11 << 11) | (bits10_5 << 5) | (bits4_1 << 1);
           if (simm & 0x1000) simm |= 0xFFFFE000; // 符号拡張
           *imm = (unsigned int)simm;
           break;
       }
       case JAL: { // J-type
           *rd = (op >> 7) & 0x1F;
           uint32_t bit20     = (op >> 31) & 0x1;
           uint32_t bits10_1  = (op >> 21) & 0x3FF;
           uint32_t bit11     = (op >> 20) & 0x1;
           uint32_t bits19_12 = (op >> 12) & 0xFF;
           int32_t simm = (bit20 << 20) | (bits19_12 << 12) | (bit11 << 11) | (bits10_1 << 1);
           if (simm & 0x100000) simm |= 0xFFE00000;
           *imm = (unsigned int)simm;
           break;
       }
       case AUIPC: case LUI: { // U-type
           *rd = (op >> 7) & 0x1F;
           *imm = op & 0xFFFFF000;
           break;
       }
       case COMP: { // R-type
           *rd  = (op >> 7)  & 0x1F;
           *rs1 = (op >> 15) & 0x1F;
           *rs2 = (op >> 20) & 0x1F;
           break;
       }
   }
}

int update_timer(unsigned char opcode) {
    switch (opcode) {
        case LD:
        case BR:
            timer+=4;
            break;
        default:
            timer+=3;
            break;
    }
 
    if (timer >= 16) {
        sysctrl.mtime+=timer / 16;
        timer %= 16;
    }

    return (csr.mie&0x80)&&(sysctrl.mtime >= sysctrl.mtimecmp);
 }

 unsigned int mem_read(void *ptr, unsigned char funct3) {
    switch (funct3) {
    case 0x0: // LB (符号拡張)
        return (int32_t)*( (volatile int8_t*)(ptr) );
    case 0x1: // LH (符号拡張)
        return (int32_t)*( (volatile int16_t*)(ptr) );
    case 0x2: // LW
        return *( (volatile uint32_t*)(ptr) );
    case 0x4: // LBU
        return *( (volatile uint8_t*)(ptr) );
    case 0x5: // LHU
        return *( (volatile uint16_t*)(ptr) );
    default:
        return 0;
    }
}

void mem_write(void *ptr, unsigned int wdata, unsigned char funct3) {
    switch (funct3) {
    case 0x0: // SB
        *( (volatile uint8_t*) (ptr) ) = (uint8_t) wdata;
        break;
    case 0x1: // SH
        *( (volatile uint16_t*)(ptr) ) = (uint16_t)wdata;
        break;
    case 0x2: // SW
        *( (volatile uint32_t*)(ptr) ) = (uint32_t)wdata;
        break;
    default:
        break;
    }
}

unsigned char mem_io_access(unsigned int laddr,unsigned int *paddr){

    if(csr.mstatus&0x1){
        //プロセス実行中
        if(laddr<csr.memsize){
            *paddr=laddr+csr.memoffset;
            return IO_MEMORY;
        }
        else return IO_MEM_FAULT;
    }
    else{
        //OS実行中
        *paddr=laddr;
        if(laddr<MEMORY_SIZE) return IO_MEMORY;
        else switch(laddr&0x100010c0){
            case UART_0_ADDR:
            case UART_1_ADDR:
                return IO_UART;
            case GPIO_ADDR:
                return IO_GPIO;
            case SYSCTRL_ADDR:
                return IO_SYSCTRL;
            default:
                return IO_MEM_FAULT;//無効なアドレス
        }
    }
}