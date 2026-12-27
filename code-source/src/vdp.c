#include "machine.h"
#include <string.h>
u32 fb[FBH][FBW]; int vid_w=320;
#define V M.v
void vdp_reset(void){ memset(&V,0,sizeof V); V.reg[15]=2; }
static inline void vw8(u32 a,u8 d){ V.vram[a&0xFFFF]=d; }
static void data_w(u32 v){
  switch(V.code&15){
    case 1: if(V.addr&1) v=((v&0xFF)<<8)|(v>>8&0xFF); vw8(V.addr&~1u,v>>8); vw8(V.addr|1,v); break;
    case 3: V.cram[(V.addr>>1)&63]=v&0xEEE; break;
    case 5: { u32 i=(V.addr>>1)&63; if(i<40) V.vsram[i]=v&0x7FF; } break; }
  V.addr=(V.addr+V.reg[15])&0xFFFF; }
static void dma(void){
  u32 len=V.reg[19]|V.reg[20]<<8; if(!len) len=0x10000;
  u32 src=(V.reg[21]|V.reg[22]<<8|(V.reg[23]&0x7F)<<16)<<1;
  if((V.reg[23]>>7)==0){
    int blank=V.vblank||!(V.reg[1]&0x40), words=blank?((V.code&15)==1?102:204):((V.code&15)==1?9:18);
    S.cyc-=(s32)((u64)len*488/words);
    while(len--){ data_w(R16(src)); src=(src&0xFE0000)|((src+2)&0x1FFFF); }
  } else if((V.reg[23]>>6)==3){ u32 s=(src>>1)&0xFFFF; while(len--){ vw8(V.addr,V.vram[s]); s=(s+1)&0xFFFF; V.addr=(V.addr+V.reg[15])&0xFFFF; } }
  else { V.fill=1; return; }
  V.reg[19]=V.reg[20]=0; src>>=1; V.reg[21]=src; V.reg[22]=src>>8; }
u32 vdp_r(u32 a){ a&=0x1E;
  if(a<4){ u32 r=0; V.pending=0; switch(V.code&15){ case 0: r=V.vram[V.addr&0xFFFE]<<8|V.vram[V.addr|1]; break; case 8: r=V.cram[(V.addr>>1)&63]; break; case 4: { u32 i=(V.addr>>1)&63; r=i<40?V.vsram[i]:0; } } V.addr=(V.addr+V.reg[15])&0xFFFF; return r; }
  if(a<8){ V.pending=0; return 0x3600|((V.vblank||!(V.reg[1]&0x40))?8:0)|(V.vint_pending?0x80:0)|((S.cyc&0x1FF)<90?4:0)|mach_pal; }
  if(a<16){ int l=V.line; if(mach_pal){ if(l>258) l-=57; } else if(l>234) l-=6; int h=(122-(S.cyc>122?122:S.cyc<0?0:S.cyc))*210/122; return (l&0xFF)<<8|(h&0xFF); }
  return 0xFFFF; }
void vdp_w(u32 a,u32 v){ a&=0x1E;
  if(a<4){ V.pending=0;
    if(V.fill){ V.fill=0; u32 len=V.reg[19]|V.reg[20]<<8; if(!len) len=0x10000; data_w(v);
      if((V.code&15)==1) while(len--){ vw8(V.addr^1,v>>8); V.addr=(V.addr+V.reg[15])&0xFFFF; }
      V.reg[19]=V.reg[20]=0; return; }
    data_w(v); return; }
  if(a<8){
    if(!V.pending){
      if((v&0xC000)==0x8000){ int r=(v>>8)&31; if(r<24) V.reg[r]=v; V.code&=0x3C; return; }
      V.code=(V.code&0x3C)|(v>>14); V.addr=(V.addr&0xC000)|(v&0x3FFF); V.pending=1; return; }
    V.pending=0; V.code=(V.code&3)|((v>>2)&0x3C); V.addr=(V.addr&0x3FFF)|((v&3)<<14);
    if((V.code&0x20)&&(V.reg[1]&0x10)) dma();
    return; }
  if(a>=16&&a<24) snd_psg_w(v&0xFF); }

/* ---- rendu ligne par ligne ---- */
static int HW=320;
static u8 la[400],lb[400],ls[400]; /* bits: 0-3 couleur, 4-5 palette, 6 priorite */
#define OX 32
static const u8 psz[4]={32,64,32,128};
static void cell(u8*o,u16 e,int row){ /* 8 pixels */
  if(e&0x1000) row^=7;
  const u8*p=&V.vram[((e&0x7FF)*32+row*4)&0xFFFF]; u8 at=((e>>13)&3)<<4|((e>>15)<<6);
  if(e&0x800) for(int i=0;i<4;i++){ u8 b=p[3-i]; o[i*2]=(b&15)|at; o[i*2+1]=(b>>4)|at; }
  else for(int i=0;i<4;i++){ u8 b=p[i]; o[i*2]=(b>>4)|at; o[i*2+1]=(b&15)|at; } }
static void plane(u8*out,int y,u32 base,int hs,int which){
  int pw=psz[V.reg[16]&3], ph=psz[(V.reg[16]>>4)&3];
  for(int x=(hs&7)-8;x<HW;x+=8){
    int vs; if(V.reg[11]&4){ int c=x<0?0:x>>4; vs=V.vsram[c*2+which]; } else vs=V.vsram[which];
    int py=(y+vs)&(ph*8-1), px=((x-hs)>>3)&(pw-1); u32 a=(base+((py>>3)*pw+px)*2)&0xFFFF; cell(out+OX+x,V.vram[a]<<8|V.vram[a|1],py&7); } }
static u32 rgb(u16 c,int m){ static const u8 L[8]={0,52,87,116,144,172,206,255};
  int b=(c>>9)&7,g=(c>>5)&7,r=(c>>1)&7; u32 R=L[r],G=L[g],B=L[b]; if(m==0){R/=2;G/=2;B/=2;} if(m==2){R=127+R/2;G=127+G/2;B=127+B/2;} return 0xFF000000u|R<<16|G<<8|B; }
int vid_render=1;
void vdp_line(int y){
  if(!vid_render) return;
  if(y==0){ HW=(V.reg[12]&1)?320:256; vid_w=HW; } u32*o=fb[y];
  if(!(V.reg[1]&0x40)){ u32 c=0xFF000000u; for(int i=0;i<HW;i++) o[i]=c; return; }
  u32 ht=(V.reg[13]&0x3F)<<10; int hl; switch(V.reg[11]&3){ case 0: hl=0; break; case 1: hl=y&7; break; case 2: hl=y&~7; break; default: hl=y; }
  u32 ha=(ht+hl*4)&0xFFFF;
  plane(lb,y,(V.reg[4]&7)<<13,(V.vram[ha+2]<<8|V.vram[ha+3])&0x3FF,1);
  plane(la,y,(V.reg[2]&0x38)<<10,(V.vram[ha]<<8|V.vram[ha+1])&0x3FF,0);
  { /* fenetre */ int ww=HW==320?64:32, wy=(V.reg[18]&31)*8, wx=(V.reg[17]&31)*16; int full=(V.reg[18]&0x80)?y>=wy:y<wy; int a,b;
    if(full){a=0;b=HW;} else if(V.reg[17]&0x80){a=wx;b=HW;} else {a=0;b=wx<HW?wx:HW;}
    u32 base=(V.reg[3]&(HW==320?0x3C:0x3E))<<10; for(int x=a;x<b;x+=8){ u32 ad=(base+((y>>3)*ww+(x>>3))*2)&0xFFFF; cell(la+OX+x,V.vram[ad]<<8|V.vram[ad|1],y&7);} }
  memset(ls+OX,0,HW);
  { u32 sat=(V.reg[5]&(HW==320?0x7E:0x7F))<<9; int idx=0,n=0,mask=0,ns=HW/4; /* sans la limite de sprites par ligne : pas de clignotement */
    for(int k=0;k<ns;k++){ const u8*p0=&V.vram[(sat+idx*8)&0xFFFF]; int sy=((p0[0]<<8|p0[1])&0x3FF)-128, h=(p0[2]&3)+1,w=((p0[2]>>2)&3)+1; u16 at=p0[4]<<8|p0[5]; int sxr=(p0[6]<<8|p0[7])&0x1FF;
      if(y>=sy&&y<sy+h*8){ if(sxr==0){ if(n) mask=1; } n++;
        if(!mask&&sxr){ int sx=sxr-128, r=y-sy; if(at&0x1000) r=h*8-1-r; u8 pal=((at>>13)&3)<<4|((at>>15)<<6);
          for(int c=0;c<w;c++){ int cc=(at&0x800)?w-1-c:c; const u8*p=&V.vram[(((at&0x7FF)+cc*h+(r>>3))*32+(r&7)*4)&0xFFFF];
            for(int i=0;i<8;i++){ int q=(at&0x800)?7-i:i; u8 b=(p[q>>1]>>((q&1)?0:4))&15; int X=sx+c*8+i; if(b&&X>=0&&X<HW&&!(ls[OX+X]&15)) ls[OX+X]=b|pal; } } } }
      idx=p0[3]&0x7F; if(!idx||idx>=ns) break; } }
  u32 pal[3][64]; int sh=V.reg[12]&8; for(int i=0;i<64;i++){ pal[1][i]=rgb(V.cram[i],1); if(sh){ pal[0][i]=rgb(V.cram[i],0); pal[2][i]=rgb(V.cram[i],2);} }
  int bg=V.reg[7]&63, l8=V.reg[0]&0x20;
  for(int x=0;x<HW;x++){ u8 a=la[OX+x],b=lb[OX+x],s=ls[OX+x]; int c,m=1;
    if(sh&&!((a|b)&0x40)) m=0;
    int hi=((a&0x40)&&(a&15))||((b&0x40)&&(b&15));
    if((a&0x40)&&(a&15)) c=a&63; else if((b&0x40)&&(b&15)) c=b&63; else if(a&15) c=a&63; else if(b&15) c=b&63; else c=bg;
    if((s&15)&&((s&0x40)||!hi)){ if(sh&&(s&63)==62) m=m?2:1; else if(sh&&(s&63)==63) m=0; else { c=s&63; if(sh&&(s&0x40)) m=1; } }
    if(l8&&x<8) c=bg;
    o[x]=pal[m][c]; } }
