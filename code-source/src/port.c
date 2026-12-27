/* Points d'accroche dans le jeu.
   Joueurs en FF9E5A et FF9F30 : +2E credits, +B8 energie. Scene en FF248A (17+2n : annonce du niveau n+1), suivante en FF247C. */
#include "machine.h"
#include "port.h"
PortCfg pc;
#define Wd(a) (M.ram[(a)&0xFFFF]<<8|M.ram[((a)+1)&0xFFFF])
static int player(u32 a){ a&=0xFFFF; return a==0x9E5A||a==0x9F30; }
int port_hook(u32 at){
  switch(at){
    case 0x56EC: case 0x5E88:                       /* perte d'energie */
      if(player(S.a[2])){ if(pc.god&&(s16)S.d[0]>0) S.d[0]&=0xFFFF0000u; } else if(pc.ko) S.d[0]=(S.d[0]&0xFFFF0000u)|999;
      break;
    case 0x6B06: if(pc.credits&&player(S.a[0])&&(s16)S.d[0]<0) S.d[0]&=0xFFFF0000u; break;   /* credit utilise */
    case 0x3892: if(pc.level&&Wd(0x248A)==16&&Wd(0x247C)==17) M.ram[0x247D]=17+2*(pc.level-1); break; }   /* apres le choix du heros */
  return 0; }
void port_marks(void){ static const u32 h[]={0x56EC,0x5E88,0x6B06,0x3892}; for(unsigned i=0;i<sizeof h/sizeof*h;i++) cpu_mark(h[i]); }
/* Le pilote sonore du jeu tourne sur les interruptions : on lance la musique, puis le 68000 boucle sur place. */
void song_start(int n){
  M.ram[0xF800]=0x60; M.ram[0xF801]=0xFE; M.ram[0x0E0C]=0; M.ram[0xFF70]=0; S.a[7]=0xFFFFF000u; W32(S.a[7],0xFFFFF800u);
  S.d[0]=n; S.pc=0xFD00C; S.imask=0; S.sbit=1; M.ram[0x0EA6]=1; }
