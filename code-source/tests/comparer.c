/* meme partie dans mon moteur et Genesis Plus GX : memoire, image, son */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include "machine.h"
#include "port.h"
#include "sync.h"
static u16 rp[2]; static u16 rfb[240][400]; static int rw,rh; static double renv; static long rcnt; static FILE*ra,*oa;
static _Bool env(unsigned c,void*d){ c&=0xffff; if(c==10) return *(int*)d==2; if(c==9||c==31){ *(const char**)d="/tmp"; return 1; } if(c==15){ const char**v=d; v[1]=!strcmp(v[0],"genesis_plus_gx_region_detect")?"ntsc-u":0; return v[1]!=0; } if(c==17){ *(_Bool*)d=0; return 1; } return 0; }
static void vid(const void*d,unsigned w,unsigned h,size_t p){ if(!d) return; rw=w; rh=h; for(unsigned y=0;y<h&&y<240;y++) memcpy(rfb[y],(const char*)d+y*p,(w>400?400:w)*2); }
static void aud(s16 l,s16 r){} static size_t ab(const s16*d,size_t n){ for(size_t i=0;i<n;i++){ double m=(d[i*2]+d[i*2+1])/2.; renv+=m*m; } rcnt+=n; if(ra) fwrite(d,4,n,ra); return n; }
static void poll(void){} static s16 inp(unsigned p,unsigned dv,unsigned i,unsigned b){ static const int m[16]={16,64,0,128,1,2,4,8,32}; int r=0; if(p>1) return 0; if(b==256){ for(int k=0;k<9;k++) if(rp[p]&m[k]) r|=1<<k; return r; } return b<9&&(rp[p]&m[b])?1:0; }
struct gi{const char*p;const void*d;size_t s;const char*m;};
static void shot2(const char*n){ FILE*o=fopen(n,"wb"); int W=vid_w; fprintf(o,"P6 %d 224 255\n",W*2+4); for(int y=0;y<224;y++){ for(int x=0;x<W;x++){ u32 c=fb[y][x]; fputc(c>>16,o);fputc(c>>8,o);fputc(c,o);} for(int k=0;k<12;k++) fputc(255,o); for(int x=0;x<W;x++){ u16 c=rfb[y][x]; fputc((c>>11)*8,o);fputc((c>>5&63)*4,o);fputc((c&31)*8,o);} } fclose(o); }
static int lv(int v){ static const int L[8]={0,52,87,116,144,172,206,255}; for(int i=0;i<8;i++) if(L[i]==v) return i; return -9; }
int main(int c,char**v){ /* so rom script images decalage sortie */
  void*L=dlopen(v[1],RTLD_NOW|RTLD_LOCAL|RTLD_DEEPBIND); if(!L){ puts(dlerror()); return 1; }
  FILE*f=fopen(v[2],"rb"); fread(rom,1,ROMTOP,f); fclose(f); int total=atoi(v[4]),D=atoi(v[5]); const char*out=v[6];
  #define F(n) ((void(*)())dlsym(L,n))
  F("retro_set_environment")(env);F("retro_set_video_refresh")(vid);F("retro_set_audio_sample")(aud);F("retro_set_audio_sample_batch")(ab);F("retro_set_input_poll")(poll);F("retro_set_input_state")(inp); F("retro_init")();
  struct gi g={v[2],rom,ROMTOP,0}; u8*copy=malloc(ROMTOP); memcpy(copy,rom,ROMTOP); g.d=copy; if(!((_Bool(*)(struct gi*))dlsym(L,"retro_load_game"))(&g)) return 2;
  u8*ram=dlsym(L,"work_ram"),*vr=dlsym(L,"vram"),*zr=dlsym(L,"zram"); void(*run)(void)=dlsym(L,"retro_run");
  if(getenv("AUDIO")){ char n[300]; snprintf(n,300,"%s/ref.raw",out); ra=fopen(n,"wb"); snprintf(n,300,"%s/nous.raw",out); oa=fopen(n,"wb"); }
  snd_init(48000); machine_init(); FILE*s=fopen(v[3],"r"); int nf,np,nm; int ok=fscanf(s,"%d %d %i",&nf,&np,&nm)==3; u16 pad[2]={0,0};
  for(int i=0;i<D;i++) run(); renv=0;rcnt=0;
  long bad=0,badimg=0; int rows=0,since=0; double oe=0; long oc=0; int pk=-1;
  int SY=getenv("SYNC")?atoi(getenv("SYNC")):0; long perscene[64][3]={0};
  for(int i=0;i<total;i++){ if(SY&&i>10&&i%SY==0) sync_from(L); while(ok&&nf<=i){ pad[np]=nm; ok=fscanf(s,"%d %d %i",&nf,&np,&nm)==3; } rp[0]=pad_in[0]=pad[0]; rp[1]=pad_in[1]=pad[1];
    run(); machine_frame(); for(int k=0;k<snd_n;k++){ double m=(snd_buf[k*2]+snd_buf[k*2+1])/2.; oe+=m*m; } oc+=snd_n; if(oa) fwrite(snd_buf,4,snd_n,oa); snd_n=0;
    int dr=0,lo=0; for(int k=0;k<65536;k++) if(M.ram[k]!=ram[k^1]){ if(!dr) lo=k; dr++; }
    static u16 rprev[240][400]; static int prevok; static long eqp,eqn,neither; static u32 oprev[224][320]; static int oprevw,diprev;
    #define DF(FB,RB,n) ({ int q=0; for(int y=0;y<224;y++) for(int x=0;x<rw;x++){ u32 a=FB[y][x]; u16 b=RB[y][x]; int r5=b>>11,g6=b>>5&63,b5=b&31; if((int)lround(r5/4.13)!=lv(a>>16&255)||(int)lround(g6/8.4)!=lv(a>>8&255)||(int)lround(b5/4.13)!=lv(a&255)) q++; } q; })
    { static int pend; if(pend){ int nx=DF(oprev,rfb,0); if(nx<40) eqn++; else { neither++; if(getenv("VERB")) printf("  ni avant ni apres : image %d (%d, suivante %d)\n",i-1,pend,nx); } pend=0; }
      if(rw==vid_w){ int d0=DF(fb,rfb,0); if(d0>40){ int dp=DF(fb,rprev,0); if(dp<40) eqp++; else pend=d0; } } memcpy(oprev,fb,sizeof fb); memcpy(rprev,rfb,sizeof rfb); if(i==total-1) printf("DECALAGE : comme la precedente %ld, comme la suivante %ld, ni l'une ni l'autre %ld\n",eqp,eqn,neither); }
    int di=0; if(rw!=vid_w) di=-1; else for(int y=0;y<224;y++) for(int x=0;x<rw;x++){ u32 a=fb[y][x]; u16 b=rfb[y][x]; int r5=b>>11,g6=b>>5&63,b5=b&31; if(abs((int)lround(r5/4.13)-lv(a>>16&255))>0||abs((int)lround(g6/8.4)-lv(a>>8&255))>0||abs((int)lround(b5/4.13)-lv(a&255))>0) di++; }
    { int q=ram[0x248B^1]&63; perscene[q][0]++; if(di) perscene[q][1]++; if(di>2000||di<0) perscene[q][2]++; }
    if(dr>64) bad++; if(di) badimg++;
    int k=(M.ram[0x248B]<<8)|M.ram[0xBDD5], rk=(ram[0x248B^1]<<8)|ram[0xBDD5^1]; if(k!=pk||(i%600)==599){ printf("%d scene %d/%d zone %d/%d ram %d (%04X) img %d | cumul ram %ld img %ld son %.0f/%.0f\n",i,k>>8,rk>>8,k&255,rk&255,dr,lo,di,bad,badimg,sqrt(oe/(oc+1)),sqrt(renv/(rcnt+1))); fflush(stdout); pk=k; if(i%600==599){ oe=renv=0; oc=rcnt=0; } }
    int ev=getenv("EV")?atoi(getenv("EV")):0; if(i<(getenv("FROMBAD")?atoi(getenv("FROMBAD")):0)) ; else if((ev&&i%ev==0)||(di>(getenv("MIN")?atoi(getenv("MIN")):0)&&rows<atoi(getenv("MAXBAD")?getenv("MAXBAD"):"0")&&since<=0)){ char n[300]; snprintf(n,300,"%s/%s%06d.ppm",out,di?"X":"c",i); shot2(n); if(di){ rows++; since=(getenv("GAP")?atoi(getenv("GAP")):30); } } since--; }
  for(int q=0;q<64;q++) if(perscene[q][0]) printf("BILAN scene %d : %ld images, %ld differentes, %ld tres differentes\n",q,perscene[q][0],perscene[q][1],perscene[q][2]);
  return 0; }
