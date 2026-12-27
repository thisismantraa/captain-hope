#include "machine.h"
#include "port.h"
#include "../third/z80.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
Cpu S; Machine M; u8 rom[ROMTOP]; u16 pad_in[2]; int mach_pal;
static z80 Z;
#ifdef TESTS
z80*mach_z80(void){ return &Z; }
#endif

/* ---- 68000 ---- */
void cpu_reset(void){ memset(&S,0,sizeof S); S.imask=7; S.sbit=1; S.a[7]=R32(0); S.pc=R32(4); }
int cpu_irq(int l){
  if(l<=S.imask) return 0;
  u32 sr=getsr(); S.imask=l; S.a[7]-=4; W32(S.a[7],S.pc); S.a[7]-=2; W16(S.a[7],sr);
  S.pc=R32(0x60+l*4); S.cyc-=44; return 1; }

/* ---- manettes ---- */
static u8 io_read(u32 a){
  int i=(a>>1)&15;
  if(i==0) return mach_pal?0xE0:0xA0;
  if(i>=1&&i<=3){
    if(i==3) return M.io_data[2]|0x7F;
    u16 p=pad_in[i-1]; u8 th=(M.io_ctrl[i-1]&0x40)?(M.io_data[i-1]&0x40):0x40, r;
    if(th) r=0x40|(~p&0x3F); else r=(~p&3)|((~p>>2)&0x30);
    return (M.io_data[i-1]&(M.io_ctrl[i-1]|0x80))|(r&~M.io_ctrl[i-1]&0x7F);
  }
  if(i>=4&&i<=6) return M.io_ctrl[i-4];
  return 0xFF; }
static void io_write(u32 a,u8 v){ int i=(a>>1)&15; if(i>=1&&i<=3) M.io_data[i-1]=v; else if(i>=4&&i<=6) M.io_ctrl[i-4]=v; }

/* ---- Z80 ---- */
static u8 zr(void*u,u16 a){ (void)u;
  if(a<0x4000) return M.zram[a&0x1FFF];
  if(a<0x6000) return snd_ym_r();
  if(a>=0x8000){ u32 g=M.zbank|(a&0x7FFF); if(g<ROMTOP) return rom[g]; if(g>=0xE00000) return M.ram[g&0xFFFF]; }
  return 0xFF; }
static void zw(void*u,u16 a,u8 v){ (void)u;
  if(a<0x4000) M.zram[a&0x1FFF]=v;
  else if(a<0x6000) snd_ym_w(a&3,v);
  else if(a<0x6100) M.zbank=((M.zbank>>1)|((u32)(v&1)<<23))&0xFF8000;
  else if(a>=0x7F00&&a<0x7F20) { if((a&0x1F)>=0x10) snd_psg_w(v); }
  else if(a>=0x8000){ u32 g=M.zbank|(a&0x7FFF); if(g>=0xE00000) M.ram[g&0xFFFF]=v; } }
static u8 zin(z80*z,u8 p){(void)z;(void)p;return 0xFF;}
static void zout(z80*z,u8 p,u8 v){(void)z;(void)p;(void)v;}
/* Le Z80 rattrape le 68000 : a chaque quart de ligne, et des que le jeu prend ou rend son bus. */
static void z_sync(void){
  u32 now=M.clk-(S.cyc>0?S.cyc:0), e=now-M.zlast; M.zlast=now; M.zfrac+=e*7; s32 c=M.zfrac/15; M.zfrac%=15;
  if(M.zreset||M.zbusreq){ M.zcyc=0; return; }
  M.zcyc+=c; while(M.zcyc>0){ unsigned long t=Z.cyc; z80_step(&Z); M.zcyc-=(s32)(Z.cyc-t); } }
static void z_reset(void){ z80_init(&Z); Z.read_byte=zr; Z.write_byte=zw; Z.port_in=zin; Z.port_out=zout; }

/* ---- bus 68000 ---- */
static u32 a1r(u32 a){
  if(a<0xA10000){ a&=0x7FFF; if(a<0x4000) return M.zram[a&0x1FFF]; if(a<0x6000) return snd_ym_r(); return 0xFF; }
  if(a<0xA10020) return io_read(a);
  if((a&~1u)==0xA11100) return (a&1)?0:!(M.zbusreq&&!M.zreset);
  return 0; }
static void a1w(u32 a,u8 v){
  if(a<0xA10000){ a&=0x7FFF; if(a<0x4000) M.zram[a&0x1FFF]=v; else if(a<0x6000) snd_ym_w(a&3,v); else if(a<0x6100) zw(0,a,v); else if(a>=0x7F10) snd_psg_w(v); return; }
  if(a<0xA10020){ if(a&1) io_write(a,v); return; }
  if(a==0xA11100||a==0xA11200) z_sync();
  if(a==0xA11100) M.zbusreq=v&1;
  else if(a==0xA11200){ if(!(v&1)){ M.zreset=1; z_reset(); } else M.zreset=0; } }
u32 R8(u32 a){ a&=0xFFFFFF;
  if(a<ROMTOP) return rom[a]; if(a>=0xE00000) return M.ram[a&0xFFFF];
  if(a>=0xA00000&&a<0xA20000) return a1r(a);
  if(a>=0xC00000&&a<0xC00020){ u32 v=vdp_r(a&~1u); return (a&1)?v&0xFF:v>>8; }
  return 0; }
u32 R16(u32 a){ a&=0xFFFFFF;
  if(a<ROMTOP-1) return rom[a]<<8|rom[a+1]; if(a>=0xE00000){ a&=0xFFFF; return M.ram[a]<<8|M.ram[(a+1)&0xFFFF]; }
  if(a>=0xC00000&&a<0xC00020) return vdp_r(a);
  if(a>=0xA10000&&a<0xA10020) return a1r(a|1)*0x101;
  if(a>=0xA00000&&a<0xA20000) return a1r(a)<<8|a1r(a+1);
  return 0; }
u32 R32(u32 a){ u32 h=R16(a); return h<<16|R16(a+2); }
void W8(u32 a,u32 v){ a&=0xFFFFFF; v&=0xFF;
  if(a>=0xE00000) M.ram[a&0xFFFF]=v;
  else if(a>=0xA00000&&a<0xA20000) a1w(a,v);
  else if(a>=0xC00000&&a<0xC00020) vdp_w(a&~1u,v*0x101); }
void W16(u32 a,u32 v){ a&=0xFFFFFF; v&=0xFFFF;
  if(a>=0xE00000){ a&=0xFFFF; M.ram[a]=v>>8; M.ram[(a+1)&0xFFFF]=v; }
  else if(a>=0xC00000&&a<0xC00020) vdp_w(a,v);
  else if(a>=0xA10000&&a<0xA10020) a1w(a|1,v);
  else if(a>=0xA00000&&a<0xA20000){ a1w(a,v>>8); if(a<0xA10000) a1w(a+1,v); } }
void W32(u32 a,u32 v){ W16(a,v>>16); W16(a+2,v); }

/* ---- boucle principale : 262 lignes, ou 313 en 50 Hz ---- */
void machine_init(void){ memset(&M,0,sizeof M); vdp_reset(); z_reset(); M.zreset=1; M.zbusreq=0; cpu_reset(); }
static void cpu_line(int cyc){
  S.cyc+=cyc; M.clk+=cyc;
  while(S.cyc>0){
    if(M.v.vint_pending&&(M.v.reg[1]&0x20)){ if(cpu_irq(6)) M.v.vint_pending=0; }
    else if(M.v.hint_pending&&(M.v.reg[0]&0x10)){ if(cpu_irq(4)) M.v.hint_pending=0; }
    cpu_run(); } }
void machine_frame(void){
  int nl=mach_pal?313:262;
  for(int n=0;n<nl;n++){ int y=n+224; if(y>=nl) y-=nl;   /* retour d'ecran d'abord, puis affichage : les touches agissent des l'image suivante */
    M.v.line=y;
    if(y<=224){ if(y==0) M.v.hcount=M.v.reg[10]; else if(--M.v.hcount<0){ M.v.hcount=M.v.reg[10]; M.v.hint_pending=1; } }
    else M.v.hcount=M.v.reg[10];
    if(y==0) M.v.vblank=0;
    if(y==224){ M.v.vblank=1; cpu_line(20); z_sync(); M.v.vint_pending=1; Z.int_pending=1; Z.int_data=0xFF; }
    if(y==225) Z.int_pending=0;
    /* le 68000 et le Z80 avancent en alternance fine pour les dialogues sonores */
    cpu_line(122); z_sync();
    if(y<224) vdp_line(y);
    cpu_line(122); z_sync(); cpu_line(122); z_sync(); cpu_line(122); z_sync();
    snd_line();
  }
  M.frame++; }

/* ---- sauvegardes ---- */
#define MAGIC 0x31504843u
size_t state_size(void){ return 4+sizeof S+sizeof M+sizeof Z+snd_state(0,1); }
void state_save(u8*b){ u32 m=MAGIC; memcpy(b,&m,4); b+=4; memcpy(b,&S,sizeof S); b+=sizeof S; memcpy(b,&M,sizeof M); b+=sizeof M; memcpy(b,&Z,sizeof Z); b+=sizeof Z; snd_state(b,1); }
int state_load(const u8*b,size_t n){ u32 m; if(n!=state_size()) return 0; memcpy(&m,b,4); if(m!=MAGIC) return 0; b+=4;
  memcpy(&S,b,sizeof S); b+=sizeof S; memcpy(&M,b,sizeof M); b+=sizeof M; memcpy(&Z,b,sizeof Z); b+=sizeof Z;
  Z.read_byte=zr; Z.write_byte=zw; Z.port_in=zin; Z.port_out=zout; Z.userdata=0; snd_state((u8*)b,0); return 1; }
