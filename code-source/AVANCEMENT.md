# Captain Hope - notes techniques

- 1.4 : lanceur "planche de bande dessinee" (`src/planche.h`), xBRZ 12x en deux passes, acceleration et retour en arriere, une image de retard en moins.
  Partie entiere comparee image par image a Genesis Plus GX (outil : `tests/comparer.c`). Les ecarts restants viennent de la limite de sprites
  par ligne de la console, absente ici, et d'elements dessines une image plus tot ou plus tard.
- 1.3 : agrandissement toujours net (`sharp` dans `src/main.cpp`) ; l'ancien mode "agrandis", flou, est retire.
- 1.2 : image de fond du lanceur au choix (`fond.jpg`, `.png` ou `.bmp` a cote du programme), floutee par le programme. Jamais dans le depot.
- 1.1 : lanceur, jaquette et icone en style comics, avec une equipe de heros originale (`res/images.py`).
- 1.0 : premiere version, sur la base d'Altered Hope 1.4.
- Le jeu affiche en 256 pixels de large (320 pour le logo). `src/machine.c` : interruptions prises des que le masque tombe, et Z80
  resynchronise a chaque prise de bus. Sans cela la musique ralentit pendant les chargements.
- Pas de vrai 16/9 : le jeu ne garde en memoire que 512 pixels de decor et en ecrase une partie avec les images des boss.
- Variables : joueurs en FF9E5A et FF9F30 (+2E credits, +B8 energie), scene en FF248A (niveaux : 18, 20, 22, 24, 26), zone en FFBDD4, camera en FF9E16.
- Cheats : `src/port.c`. Musique du lanceur : le pilote sonore du jeu, appele en FD00C avec le numero du morceau.
- Test sans ecran : `make`, puis `build/linux/headless ROM tests/scripts/partie.txt DOSSIER IMAGES INTERVALLE` ; variables GOD, CRED, KO, LEVEL, PAL, AREAS, STATE.
