/* Le materiel que le jeu voit : memoire, video, son, manettes. */
#pragma once
#include "types.h"
#include "cpu68k.h"
#ifdef __cplusplus
extern "C" {
#endif
#define FBW 320
#define FBH 224
typedef struct {
  u8 vram[0x10000]; u16 cram[64], vsram[40]; u8 reg[32];
  u32 addr; u8 code, pending, fill, vint_pending, hint_pending, vblank; u16 status; s32 hcount, line;
} Vdp;
typedef struct {
  u8 ram[0x10000], zram[0x2000];
  Vdp v;
  u8 io_data[3], io_ctrl[3];
  u8 zbusreq, zreset; u32 zbank; s32 zcyc; u32 clk,zlast,zfrac;   /* temps du 68000, dernier instant ou le Z80 a ete mis a jour */
  u32 frame;
} Machine;
extern Machine M;
#define ROMTOP 0x100000
extern u8 rom[ROMTOP];
extern u16 pad_in[2];       /* bits: 0 haut 1 bas 2 gauche 3 droite 4 B 5 C 6 A 7 Start (1 = appuye) */
enum { P_UP=1,P_DOWN=2,P_LEFT=4,P_RIGHT=8,P_B=16,P_C=32,P_A=64,P_START=128 };

void machine_init(void);
void machine_frame(void);   /* une image de 1/60 s */
size_t state_size(void); void state_save(u8*); int state_load(const u8*,size_t);

/* video */
extern u32 fb[FBH][FBW];
extern int vid_w;                 /* largeur de la derniere image : 256 ou 320 */
extern int vid_render;            /* 0 : ne pas dessiner */
extern int mach_pal;              /* 1 : 50 Hz (313 lignes), 0 : 60 Hz (262 lignes) */
void vdp_line(int y);
u32 vdp_r(u32 a); void vdp_w(u32 a,u32 v); void vdp_reset(void);

/* son */
void snd_init(int rate); void snd_ym_w(int port,u8 v); u8 snd_ym_r(void); void snd_psg_w(u8 v);
void snd_set_speed(double k); void snd_line(void);              /* produit le son d'une ligne */
extern s16 snd_buf[8192*2]; extern int snd_n;
size_t snd_state(u8 *buf,int save);
#ifdef __cplusplus
}
#endif
