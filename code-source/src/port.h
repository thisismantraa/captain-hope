/* Tout ce que la version PC ajoute au jeu d'origine : les cheats. */
#pragma once
#include "machine.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int god, credits, level, ko; } PortCfg;   /* level : 0 normal, 1 a 5 */
extern PortCfg pc;
int  port_hook(u32 at);                        /* 1 : l'instruction a ete remplacee */
void port_marks(void); void cpu_mark(u32 a);   /* points d'accroche dans le jeu */
void song_start(int n);                        /* la console ne joue plus que la musique n */
#ifdef __cplusplus
}
#endif
