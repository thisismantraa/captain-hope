CC?=gcc
CXX?=g++
CF=-O2 -g -Isrc -Wall -Wno-misleading-indentation -Wno-unused-but-set-variable $(X)
O?=build/linux
MU=third/musashi
MUO=$(O)/cpu_rom.o $(O)/m68kcpu.o $(O)/m68kops.o $(O)/softfloat.o
CORE=$(MUO) $(O)/machine.o $(O)/vdp.o $(O)/port.o $(O)/sound.o $(O)/z80.o $(O)/ymfm_opn.o $(O)/ymfm_adpcm.o $(O)/ymfm_ssg.o
all: $(O)/headless
$(O)/%.o: src/%.c src/cpu68k.h src/machine.h src/port.h ; @mkdir -p $(O); $(CC) $(CF) -c $< -o $@
$(O)/%.o: src/%.cpp src/machine.h src/port.h ; @mkdir -p $(O); $(CXX) $(CF) -std=c++17 -c $< -o $@
$(O)/cpu_rom.o: src/cpu_rom.c src/port.h src/machine.h ; @mkdir -p $(O); $(CC) $(CF) -w -I$(MU) -c $< -o $@
$(O)/m68k%.o: $(MU)/m68k%.c ; @mkdir -p $(O); $(CC) -O2 -w -I$(MU) -c $< -o $@
$(O)/softfloat.o: $(MU)/softfloat/softfloat.c ; @mkdir -p $(O); $(CC) -O2 -w -I$(MU) -c $< -o $@
$(O)/z80.o: third/z80.c ; $(CC) -O2 -c $< -o $@
$(O)/ymfm_%.o: third/ymfm/ymfm_%.cpp ; $(CXX) -O2 -std=c++17 -c $< -o $@
$(O)/headless: tests/headless.c $(CORE) $(EXTRA); $(CC) $(CF) $^ -lstdc++ -lm -o $@
# --- programme complet ---
SDLF?=$(shell sdl2-config --cflags)
SDLL?=$(shell sdl2-config --libs)
GAMEO=$(O)/dialogue.o $(O)/main.o $(O)/xbrz.o
$(O)/main.o: src/main.cpp src/machine.h src/port.h src/planche.h src/ressources.h ; @mkdir -p $(O); $(CXX) $(CF) $(SDLF) -std=c++17 -c $< -o $@
$(O)/dialogue.o: src/dialogue.cpp ; @mkdir -p $(O); $(CXX) $(CF) $(SDLF) -std=c++17 -c $< -o $@
$(O)/xbrz.o: third/xbrz/xbrz.cpp ; $(CXX) -O3 -std=c++17 -w -DNDEBUG -c $< -o $@
$(O)/CaptainHope$(EXE): $(CORE) $(GAMEO) $(RESO) ; $(CXX) $^ $(SDLL) $(LDX) -o $@
