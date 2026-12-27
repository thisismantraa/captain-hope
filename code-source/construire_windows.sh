#!/bin/sh
# Compile CaptainHope.exe (mingw-w64 + SDL2). SDL = dossier x86_64-w64-mingw32 du paquet SDL2-devel mingw.
SDL=${SDL:-SDL2-2.30.9/x86_64-w64-mingw32}
mkdir -p build/win; x86_64-w64-mingw32-windres -I res res/app.rc -O coff -o build/win/app.o
make O=build/win EXE=.exe RESO=build/win/app.o CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix SDLF="-I$SDL/include/SDL2 -Dmain=SDL_main" \
 SDLL="-static -L$SDL/lib -lmingw32 -lSDL2main -lSDL2 -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lcomdlg32 -lversion -luuid" LDX="-mwindows -s" build/win/CaptainHope.exe
