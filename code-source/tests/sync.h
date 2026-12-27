/* copie l'etat de l'emulateur de reference dans mon moteur */
#include "../third/z80.h"
#include <link.h>
extern z80*mach_z80(void);
typedef struct { u8 map[256*40]; u32 poll[3]; s32 cyc,refc; u32 cend; u32 dar[16],pc,ppc,pdr[8],par[8],sp[5],ir,t1,s,x,n,nz,v,c,im,il,stopped; } RC;
typedef struct { u32 pc,sp,af,bc,de,hl,ix,iy,wz,af2,bc2,de2,hl2; u8 r,r2,iff1,iff2,halt,im,i,nmis,nmip,irq,aei; u32 cyc; } RZ;
static u8*B0;
static void sync_from(void*L){ static u8*ram,*vr,*zr,*cr,*vs,*rg,*hp,*vp,*io,*zst; static u32*zb; static RC*m; static RZ*z; static int init;
  if(!init){ init=1; struct link_map*lm; dlinfo(L,RTLD_DI_LINKMAP,&lm); B0=(u8*)lm->l_addr; ram=dlsym(L,"work_ram");vr=dlsym(L,"vram");zr=dlsym(L,"zram");cr=dlsym(L,"cram");vs=dlsym(L,"vsram");rg=dlsym(L,"reg");hp=dlsym(L,"hint_pending");vp=dlsym(L,"vint_pending");io=dlsym(L,"io_reg");zst=dlsym(L,"zstate");zb=dlsym(L,"zbank");m=dlsym(L,"m68k");z=dlsym(L,"Z80"); }
  for(int k=0;k<65536;k++){ M.ram[k]=ram[k^1]; M.v.vram[k]=vr[k^1]; } memcpy(M.zram,zr,8192);
  for(int i=0;i<64;i++){ u16 p=((u16*)cr)[i]; M.v.cram[i]=(p&7)<<1|(p>>3&7)<<5|(p>>6&7)<<9; } for(int i=0;i<40;i++) M.v.vsram[i]=((u16*)vs)[i]; memcpy(M.v.reg,rg,24);
  M.v.hint_pending=*hp!=0; M.v.vint_pending=*vp!=0; M.v.addr=*(u16*)(B0+0x264a7a0); M.v.code=*(B0+0x264a7a2); M.v.pending=*(B0+0x264a7a3); M.v.fill=*(B0+0x264a794);
  for(int i=0;i<8;i++){ S.d[i]=m->dar[i]; S.a[i]=m->dar[8+i]; } S.pc=m->pc&0xFFFFFF; S.x=m->x>>8&1; S.n=m->n>>7&1; S.z=m->nz; S.v=m->v>>7&1; S.c=m->c>>8&1; S.imask=m->im>>8; S.sbit=1; S.cyc=-(m->cyc/7); if(S.cyc<-488) S.cyc=-488;
  M.zbusreq=(*zst&2)!=0; M.zreset=!(*zst&1); M.zbank=*zb; M.zlast=M.clk; M.zcyc=0;
  z80*q=mach_z80(); q->pc=z->pc; q->sp=z->sp; q->ix=z->ix; q->iy=z->iy; q->mem_ptr=z->wz; q->a=z->af>>8; u8 f=z->af; q->sf=f>>7;q->zf=f>>6&1;q->yf=f>>5&1;q->hf=f>>4&1;q->xf=f>>3&1;q->pf=f>>2&1;q->nf=f>>1&1;q->cf=f&1; q->b=z->bc>>8;q->c=z->bc;q->d=z->de>>8;q->e=z->de;q->h=z->hl>>8;q->l=z->hl; q->a_=z->af2>>8;q->f_=z->af2;q->b_=z->bc2>>8;q->c_=z->bc2;q->d_=z->de2>>8;q->e_=z->de2;q->h_=z->hl2>>8;q->l_=z->hl2; q->i=z->i;q->r=z->r; q->interrupt_mode=z->im; q->iff1=z->iff1!=0;q->iff2=z->iff2!=0;q->halted=z->halt; q->int_pending=0;q->iff_delay=0; }
