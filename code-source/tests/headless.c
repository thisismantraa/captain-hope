/* Joue sans ecran. usage: headless ROM script sortie images...   script: lignes "image port masque" */
#include "machine.h"
#include "port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void shot(const char*d,int f){ char n[256]; snprintf(n,256,"%s/f%05d.ppm",d,f); FILE*o=fopen(n,"wb"); int w=vid_w; fprintf(o,"P6 %d 224 255\n",w);
  for(int y=0;y<224;y++) for(int x=0;x<w;x++){ u32 c=fb[y][x]; fputc(c>>16,o); fputc(c>>8,o); fputc(c,o);} fclose(o); }
#ifdef TRACE   /* make X=-DTRACE O=build/trace : adresses executees, ecritures surveillees (WATCH=hex,hex...) */
extern u8 tr_seen[]; extern void (*tr_w)(u32,u32,u32); extern u32 tr_pc; static u32 wt[16]; static int nw;
static void watch(u32 a,u32 v,u32 n){ a&=0xFFFFFF; for(int i=0;i<nw;i++) if(a<=wt[i]&&a+n>wt[i]) printf("W %d %06X=%0*X pc %06X\n",M.frame,a,(int)n*2,v,tr_pc); }
#endif
int main(int c,char**v){
  FILE*f=fopen(v[1],"rb"); if(!f||fread(rom,1,ROMTOP,f)!=ROMTOP) return 1; fclose(f);
  int total=atoi(v[4]), every=atoi(v[5]); 
  #define E(n) (getenv(n)?atoi(getenv(n)):0)
  pc.god=E("GOD"); pc.credits=E("CRED"); pc.level=E("LEVEL"); pc.ko=E("KO"); mach_pal=E("PAL"); int song=E("SONG"); int st=E("STATE"),from=E("FROM");
#ifdef TRACE
  if(getenv("WATCH")){ char*q=getenv("WATCH"); while(*q&&nw<16){ wt[nw++]=strtoul(q,&q,16); if(*q) q++; } tr_w=watch; }
#endif
  snd_init(48000); machine_init(); FILE*s=fopen(v[2],"r"); int nf=-1,np=0,nm=0; int ok=s&&fscanf(s,"%d %d %i",&nf,&np,&nm)==3;
  char n[256]; snprintf(n,256,"%s/a.raw",v[3]); FILE*au=fopen(n,"wb"); u32 h=0;
  for(int i=0;i<total;i++){ while(ok&&nf<=i){ pad_in[np]=nm; ok=fscanf(s,"%d %d %i",&nf,&np,&nm)==3; }
    if(song&&i==230) song_start(song); machine_frame();
    if(st&&i==st){ size_t z=state_size(); u8*b=malloc(z); state_save(b); u32 r1=0,r2=0; for(int k=0;k<300;k++) machine_frame(); for(int k=0;k<65536;k++) r1=r1*31+M.ram[k]; int r=state_load(b,z); for(int k=0;k<300;k++) machine_frame(); for(int k=0;k<65536;k++) r2=r2*31+M.ram[k]; printf("savestate %s (%d octets)\n",r&&r1==r2?"OK":"ECHEC",(int)z); state_load(b,z); snd_n=0; free(b); }
    if(getenv("SNDRAM")){ static FILE*q; if(!q) q=fopen(getenv("SNDRAM"),"wb"); fwrite(M.ram+0xD000,1,0x540,q); }
    fwrite(snd_buf,4,snd_n,au); snd_n=0; if(every&&i>=from&&i%every==0) shot(v[3],i);
    if(getenv("AREAS")){ static int pk=-1,wait=0; int k=(M.ram[0x248B]<<8)|M.ram[0xBDD5]; if(k!=pk){ pk=k; wait=100; } else if(wait&&!--wait){ char q[300]; snprintf(q,300,"%s/s%02d_%02d.bin",v[3],k>>8,k&255); FILE*z=fopen(q,"wb"); fwrite(M.ram,1,65536,z); fwrite(M.v.vram,1,65536,z); fwrite(M.v.reg,1,32,z); fclose(z); printf("image %d scene %d zone %d\n",i,k>>8,k&255); } }
    for(int k=0;k<65536;k+=2) h=h*31+M.ram[k]; }
  if(getenv("DUMP")){ FILE*q=fopen(getenv("DUMP"),"wb"); fwrite(M.ram,1,65536,q); fwrite(M.v.vram,1,65536,q); fwrite(M.v.reg,1,32,q); fclose(q); }
#ifdef TRACE
  if(getenv("SEEN")){ FILE*q=fopen(getenv("SEEN"),"wb"); fwrite(tr_seen,1,ROMTOP,q); fclose(q); }
#endif
  printf("fin image %d pc %06X hash %08X\n",M.frame,S.pc,h); return 0; }
