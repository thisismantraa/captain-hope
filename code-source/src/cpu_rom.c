/* Execute le jeu directement depuis la ROM du joueur (coeur 68000 Musashi, licence MIT).
   Aucune ligne du jeu n'est dans le programme. Les ajouts PC se branchent a quelques adresses. */
#include "machine.h"
#include "port.h"
#include "m68k.h"
#include "m68kcpu.h"
#include "m68kops.h"
#undef S
extern Cpu S;
unsigned m68k_read_memory_8(unsigned a){ return R8(a); } unsigned m68k_read_memory_16(unsigned a){ return R16(a); } unsigned m68k_read_memory_32(unsigned a){ return R32(a); }
#ifdef TRACE
extern void (*tr_w)(u32,u32,u32);
#define TW(n) if(tr_w) tr_w(a,v,n);
#else
#define TW(n)
#endif
void m68k_write_memory_8(unsigned a,unsigned v){ TW(1) W8(a,v); } void m68k_write_memory_16(unsigned a,unsigned v){ TW(2) W16(a,v); } void m68k_write_memory_32(unsigned a,unsigned v){ TW(4) W32(a,v); }
unsigned m68k_read_disassembler_8(unsigned a){ return R8(a); } unsigned m68k_read_disassembler_16(unsigned a){ return R16(a); } unsigned m68k_read_disassembler_32(unsigned a){ return R32(a); }
static void load(void){ REG_D[0]=S.d[0]; for(int i=0;i<8;i++){ REG_D[i]=S.d[i]; REG_A[i]=S.a[i]; } REG_PC=S.pc; FLAG_X=S.x?0x100:0; FLAG_N=S.n?0x80:0; FLAG_Z=S.z; FLAG_V=S.v?0x80:0; FLAG_C=S.c?0x100:0; FLAG_INT_MASK=S.imask<<8; }
static void store(void){ for(int i=0;i<8;i++){ S.d[i]=REG_D[i]; S.a[i]=REG_A[i]; } S.pc=REG_PC&0xFFFFFF; S.x=(FLAG_X>>8)&1; S.n=(FLAG_N>>7)&1; S.z=FLAG_Z; S.v=(FLAG_V>>7)&1; S.c=(FLAG_C>>8)&1; S.imask=FLAG_INT_MASK>>8; S.sbit=1; }
static u8 mark[ROMTOP]; static int ready;
void cpu_mark(u32 a){ mark[a]=1; }
static void init(void){ m68k_init(); m68k_set_cpu_type(M68K_CPU_TYPE_68000); m68k_pulse_reset(); m68k_execute(1); port_marks(); ready=1; }
/* minutage du vrai 68000 pour les operations longues entre registres */
static int extra(u32 op){ int m=(op>>3)&7,r=op&7,z=(op>>6)&7,t=op>>12; int reg=m<2||(m==7&&r==4);
  if((op&0xFFF8)==0x0280) return 2;
  if((t==8||t==9||t==12||t==13)&&z==2&&reg) return 2;
  if((t==9||t==13)&&z==7&&m<2) return 2;
  if((t==9||t==13)&&z==3&&m==7&&r==4) return -2;
  return 0; }
#ifdef TRACE
u8 tr_seen[ROMTOP]; void (*tr_w)(u32,u32,u32); u32 tr_pc;
#endif
void cpu_run(void){
  if(!ready) init();
  if(S.cyc<=0) return;
  load();
  while(S.cyc>0){
    if(((M.v.vint_pending&&(M.v.reg[1]&0x20))&&FLAG_INT_MASK<0x600)||((M.v.hint_pending&&(M.v.reg[0]&0x10))&&FLAG_INT_MASK<0x400)) break;   /* interruption acceptee des que le masque tombe */
    u32 pc=REG_PC&0xFFFFFF; if(pc<ROMTOP&&mark[pc]){ store(); if(port_hook(pc)){ load(); continue; } load(); }
    
#ifdef TRACE
    tr_pc=pc; if(pc<ROMTOP) tr_seen[pc]=1;
#endif
    REG_IR=m68k_read_memory_16(pc); REG_PC=pc+2; REG_PPC=pc;
    int base=CYC_INSTRUCTION[REG_IR]+extra(REG_IR); S.cyc-=base; SET_CYCLES(0); m68ki_instruction_jump_table[REG_IR](); S.cyc+=GET_CYCLES(); }
  store(); }
