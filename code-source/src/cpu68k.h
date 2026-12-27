/* Etat du 68000 et operations utilisees par le code recompile. */
#pragma once
#include "types.h"
typedef struct { u32 d[8],a[8],pc; u32 z; /* z: 0 = drapeau Z actif */ u8 x,n,v,c,imask,sbit,pad[2]; s32 cyc; } Cpu;
#ifdef __cplusplus
extern "C" {
#endif
extern Cpu S;
void cpu_run(void);          /* execute jusqu'a epuisement de S.cyc */
void cpu_reset(void);
int  cpu_irq(int level);     /* 1 si acceptee */
/* bus */
u32 R8(u32 a); u32 R16(u32 a); u32 R32(u32 a);
void W8(u32 a,u32 v); void W16(u32 a,u32 v); void W32(u32 a,u32 v);
#ifdef __cplusplus
}
#endif
static inline u32 getsr(void){ return (S.sbit<<13)|(S.imask<<8)|(S.x<<4)|(S.n<<3)|((S.z==0)<<2)|(S.v<<1)|S.c; }
static inline void setccr(u32 v){ S.x=(v>>4)&1; S.n=(v>>3)&1; S.z=!((v>>2)&1); S.v=(v>>1)&1; S.c=v&1; }
static inline void setsr(u32 v){ setccr(v); S.imask=(v>>8)&7; S.sbit=(v>>13)&1; }
