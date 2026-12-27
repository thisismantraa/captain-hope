/* Captain Hope : fenetre, reglages, lanceur, son et manettes. */
#include "machine.h"
#include "port.h"
#include "../third/xbrz/xbrz.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../third/stb_image.h"
#pragma GCC diagnostic pop
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <deque>
#include <filesystem>
#include <fstream>
namespace fs=std::filesystem; using std::string; using std::vector;
static u32 lerpc(u32 a,u32 b,float t){ u32 r=0; for(int s=0;s<24;s+=8){ float v=(a>>s&255)*(1-t)+(b>>s&255)*t; r|=(u32)v<<s; } return r; }

/* ================= reglages ================= */
enum { AS_ORIG,AS_169 }; enum { FI_ORIG,FI_XBRZ }; enum { FR_ORIG,FR_30,FR_60 }; enum { DI_WIN,DI_FULL,DI_BORDER };
static struct Cfg { int aspect=AS_ORIG,res=0,display=DI_BORDER,filter=FI_XBRZ,fps=FR_ORIG,showfps=0,volume=80,mvol=25,french=1,hz50=0,god=0,credits=0,level=0,ko=0,ff=1; int xkey[2]={SDL_SCANCODE_F,SDL_SCANCODE_R}; /* accelerer, reculer */
  int key[2][8]={{SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_A,SDL_SCANCODE_S,SDL_SCANCODE_D,SDL_SCANCODE_RETURN},
                 {SDL_SCANCODE_I,SDL_SCANCODE_K,SDL_SCANCODE_J,SDL_SCANCODE_L,SDL_SCANCODE_G,SDL_SCANCODE_H,SDL_SCANCODE_N,SDL_SCANCODE_BACKSPACE}}; } C;
static fs::path dir,prog; /* dir : reglages et sauvegarde ; prog : dossier du programme */
struct Res{int w,h;}; static const Res RES[2][7]={{{0,0},{960,720},{1280,960},{1440,1080},{1920,1440},{2880,2160},{0,0}},{{0,0},{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160},{0,0}}};
static const int NRES=6;
struct Fld{ const char*n; int*v; int lo,hi; };
static vector<Fld> fields(){ return {{"format",&C.aspect,0,1},{"resolution",&C.res,0,NRES-1},{"affichage",&C.display,0,2},{"pixels",&C.filter,0,1},{"images",&C.fps,0,2},{"compteur_fps",&C.showfps,0,1},{"volume",&C.volume,0,100},{"musique_lanceur",&C.mvol,0,100},{"francais",&C.french,0,1},{"vitesse_50hz",&C.hz50,0,1},{"god_mode",&C.god,0,1},{"credits_infinis",&C.credits,0,1},{"niveau",&C.level,0,5},{"coups_fatals",&C.ko,0,1},{"acceleration",&C.ff,0,2}}; }
static void cfg_load(){ std::ifstream f(dir/"captain_hope.ini"); string l; while(std::getline(f,l)){ size_t e=l.find('='); if(e==string::npos) continue; string k=l.substr(0,e); int v=atoi(l.c_str()+e+1);
    for(auto&x:fields()) if(k==x.n&&v>=x.lo&&v<=x.hi) *x.v=v;
    int p,b; if(sscanf(k.c_str(),"touche_%d_%d",&p,&b)==2&&p>=0&&p<2&&b>=0&&b<8&&v>0&&v<SDL_NUM_SCANCODES) C.key[p][b]=v; if(sscanf(k.c_str(),"touche_2_%d",&b)==1&&b>=0&&b<2&&v>0&&v<SDL_NUM_SCANCODES) C.xkey[b]=v; } }
static void cfg_save(){ std::ofstream f(dir/"captain_hope.ini"); for(auto&x:fields()) f<<x.n<<"="<<*x.v<<"\n"; for(int p=0;p<2;p++) for(int b=0;b<8;b++) f<<"touche_"<<p<<"_"<<b<<"="<<C.key[p][b]<<"\n"; for(int b=0;b<2;b++) f<<"touche_2_"<<b<<"="<<C.xkey[b]<<"\n"; }
static inline const char*L(const char*fr,const char*en){ return C.french?fr:en; }

/* ================= ROM ================= */
static vector<u8> rom0;
static u32 crc(const vector<u8>&d){ u32 c=~0u; for(u8 b:d){ c^=b; for(int i=0;i<8;i++) c=c>>1^(0xEDB88320u&-(c&1)); } return ~c; }
static bool has_rom=false; string open_rom_dialog(SDL_Window*w,const char*title); /* dialogue.cpp */
enum { ROM_OK,ROM_READ,ROM_SIZE,ROM_OTHER };
static int read_rom(const fs::path&p){ std::error_code ec; auto z=fs::file_size(p,ec); if(ec) return ROM_READ; if(z!=0x100000&&z!=0x100200) return ROM_SIZE;
  std::ifstream f(p,std::ios::binary); vector<u8> b(z); f.read((char*)b.data(),b.size()); if(!f) return ROM_READ;
  if(z==0x100200){ vector<u8> d(0x100000); for(int k=0;k<64;k++) for(int i=0;i<8192;i++){ const u8*q=&b[512+k*16384]; d[k*16384+i*2]=q[8192+i]; d[k*16384+i*2+1]=q[i]; } b=d; } /* format .smd entrelace */
  if(crc(b)!=0x43225612u) return ROM_OTHER; rom0=b; return ROM_OK; }
static bool find_rom(){ if(read_rom(dir/"captain_hope.rom")==ROM_OK) return true; std::error_code ec; for(auto it=fs::directory_iterator(prog,ec);!ec&&it!=fs::directory_iterator();it.increment(ec)){ std::error_code e2; if(it->is_regular_file(e2)&&read_rom(it->path())==ROM_OK) return true; } return false; }
static void apply_cheats(){ pc.god=C.god; pc.credits=C.credits; pc.level=C.level; pc.ko=C.ko; }

/* ================= image ================= */
static SDL_Window*win; static SDL_Renderer*ren; static SDL_Texture*tsrc,*tbig,*trt,*txb; static int tsw,tsh,tbw,tbh,trw,trh,txw,txh;
static vector<u32> frame,big; static int fw,fh; static Uint32 fserial=1,bserial; static int bfac;
static SDL_Texture*tex(SDL_Texture*&t,int&w,int&h,int W,int H,int acc,bool lin){ if(!t||w!=W||h!=H){ if(t) SDL_DestroyTexture(t); t=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,acc,W,H); w=W;h=H; } if(t) SDL_SetTextureScaleMode(t,lin?SDL_ScaleModeLinear:SDL_ScaleModeNearest); return t; }
struct Pool { vector<SDL_Thread*> th; SDL_sem*go=0,*done=0; std::function<void(int)> f; int n=1; SDL_atomic_t nx; bool quit=false;
  static int run(void*u){ Pool*p=(Pool*)u; for(;;){ SDL_SemWait(p->go); if(p->quit) return 0; int i=SDL_AtomicAdd(&p->nx,1); p->f(i); SDL_SemPost(p->done); } }
  void init(){ n=std::clamp(SDL_GetCPUCount(),1,8); go=SDL_CreateSemaphore(0); done=SDL_CreateSemaphore(0); for(int i=1;i<n;i++) th.push_back(SDL_CreateThread(run,"xbrz",this)); }
  void each(std::function<void(int)> g){ f=g; SDL_AtomicSet(&nx,1); for(int i=1;i<n;i++) SDL_SemPost(go); g(0); for(int i=1;i<n;i++) SDL_SemWait(done); }
  void stop(){ quit=true; for(int i=1;i<n;i++) SDL_SemPost(go); for(auto t:th) SDL_WaitThread(t,0); } } pool;
static void grab(){ fw=vid_w; fh=224; frame.resize(fw*fh); for(int y=0;y<fh;y++) memcpy(&frame[y*fw],fb[y],fw*4); fserial++; }
static SDL_Rect fit(int W,int H){ double a=C.aspect==AS_ORIG?4/3.:16/9.; int w=W,h=(int)lround(W/a); if(h>H){ h=H; w=(int)lround(H*a); } if(abs(w-W)<=2) w=W; if(abs(h-H)<=2) h=H; return {(W-w)/2,(H-h)/2,w,h}; }
/* Agrandissement net : chaque pixel est repete un nombre entier de fois, au moins jusqu'a la taille voulue, puis reduit. */
static void sharp(SDL_Texture*t,int w,int h,SDL_Rect d){ int kx=std::max(1,(d.w+w-1)/w),ky=std::max(1,(d.h+h-1)/h); if((kx==1&&ky==1)||(d.w==w*kx&&d.h==h*ky)){ SDL_SetTextureScaleMode(t,kx==1&&ky==1?SDL_ScaleModeLinear:SDL_ScaleModeNearest); SDL_RenderCopy(ren,t,0,&d); return; }
  if(0){ SDL_RenderCopy(ren,t,0,&d); return; }
  SDL_Texture*old=SDL_GetRenderTarget(ren); if(!tex(tbig,tbw,tbh,w*kx,h*ky,SDL_TEXTUREACCESS_TARGET,true)){ SDL_RenderCopy(ren,t,0,&d); return; } SDL_SetRenderTarget(ren,tbig); SDL_RenderCopy(ren,t,0,0); SDL_SetRenderTarget(ren,old); SDL_RenderCopy(ren,tbig,0,&d); }
/* Agrandissement xBRZ de l'image du jeu. Au-dela de 6 fois : deux passes (3 puis 4), soit 3072x2688, donc plus fin qu'un ecran 4K en hauteur.
   Si le processeur ne suit pas, on revient a une passe pour garder 60 images par seconde. */
static vector<u32> mid; static double cost2; static bool slow2;
static void scale_mt(int k,const u32*a,u32*b,int w,int h){ int n=pool.n; pool.each([&](int i){ xbrz::scale(k,a,b,w,h,xbrz::ColorFormat::RGB,xbrz::ScalerCfg(),h*i/n,h*(i+1)/n); }); }
static SDL_Texture*game_tex(int k){ if(k>6) k=slow2?6:12;
  if(bserial!=fserial||bfac!=k){ big.resize((size_t)fw*fh*k*k); if(k==12){ Uint64 t=SDL_GetPerformanceCounter(); mid.resize((size_t)fw*fh*9); scale_mt(3,frame.data(),mid.data(),fw,fh); scale_mt(4,mid.data(),big.data(),fw*3,fh*3); double ms=(SDL_GetPerformanceCounter()-t)*1000./SDL_GetPerformanceFrequency(); cost2=cost2?cost2*.95+ms*.05:std::min(ms,8.); if(cost2>10.5) slow2=true; }
    else scale_mt(k,frame.data(),big.data(),fw,fh);
    if(!tex(txb,txw,txh,fw*k,fh*k,SDL_TEXTUREACCESS_STREAMING,true)){ slow2=true; return 0; } SDL_UpdateTexture(txb,0,big.data(),fw*k*4); bserial=fserial; bfac=k; }
  return txb; }
static void draw_game(int W,int H){ /* dessine l'image du jeu dans la cible courante de W x H */
  SDL_Rect d=fit(W,H); int k=std::max((d.h+fh-1)/fh,(d.w+fw-1)/fw);
  if(C.filter==FI_XBRZ&&k>=2) if(SDL_Texture*t=game_tex(k)){ SDL_SetTextureScaleMode(t,SDL_ScaleModeNearest); sharp(t,fw*bfac,fh*bfac,d); return; }
  tex(tsrc,tsw,tsh,fw,fh,SDL_TEXTUREACCESS_STREAMING,false); SDL_UpdateTexture(tsrc,0,frame.data(),fw*4); sharp(tsrc,fw,fh,d); }
static void rsize(int&w,int&h){ w=RES[C.aspect][C.res].w; h=RES[C.aspect][C.res].h; }
static void apply_display(){
  int di=std::max(0,SDL_GetWindowDisplayIndex(win)),w,h; rsize(w,h); SDL_DisplayMode dm; SDL_GetDesktopDisplayMode(di,&dm); SDL_Rect ub; SDL_GetDisplayUsableBounds(di,&ub);
  if(C.display==DI_BORDER){ SDL_SetWindowFullscreen(win,SDL_WINDOW_FULLSCREEN_DESKTOP); }
  else if(C.display==DI_FULL){ SDL_DisplayMode want=dm,got; if(w){ want.w=w; want.h=h; } if(SDL_GetClosestDisplayMode(di,&want,&got)&&(!w||(got.w==w&&got.h==h))) SDL_SetWindowDisplayMode(win,&got); else SDL_SetWindowDisplayMode(win,&dm); SDL_SetWindowFullscreen(win,SDL_WINDOW_FULLSCREEN); }
  else { SDL_SetWindowFullscreen(win,0); SDL_SetWindowBordered(win,SDL_TRUE); double a=C.aspect==AS_ORIG?4/3.:16/9.; if(!w){ w=ub.w*3/4; h=(int)(w/a); }
    int mw=ub.w-20,mh=ub.h-50; if(w>mw){ w=mw; h=(int)(w/a); } if(h>mh){ h=mh; w=(int)(h*a); } SDL_SetWindowSize(win,w,h); SDL_SetWindowPosition(win,SDL_WINDOWPOS_CENTERED_DISPLAY(di),SDL_WINDOWPOS_CENTERED_DISPLAY(di)); }
  SDL_RenderSetVSync(ren,1); }

/* ================= son ================= */
static SDL_AudioDeviceID adev;
static vector<u8> song,cur_;
static double sndmul=1; /* > 1 : jeu accelere */
static void audio_push(bool mute,int vol=100){ if(adev&&!mute){ int q=SDL_GetQueuedAudioSize(adev)/4; for(int i=0;i<snd_n*2;i++) snd_buf[i]=(s16)(snd_buf[i]*C.volume*vol/10000); if(q<9600) SDL_QueueAudio(adev,snd_buf,snd_n*4); double e=(q-2400)/2400.; snd_set_speed((mach_pal?53203424./53693175:1)*sndmul*(1+std::clamp(e,-1.,1.)*0.004)); } snd_n=0; }

static void song_init(){ cur_.resize(state_size()); song.resize(state_size()); state_save(cur_.data()); song_start(4); state_save(song.data()); state_load(cur_.data(),cur_.size()); }
static void song_step(bool mute){ /* une console a part ne joue que la musique : la partie en pause n'est pas touchee */
  int p=mach_pal; mach_pal=0; vid_render=0; state_save(cur_.data()); state_load(song.data(),song.size()); snd_n=0; pad_in[0]=pad_in[1]=0; machine_frame(); audio_push(mute,C.mvol); state_save(song.data()); state_load(cur_.data(),cur_.size()); vid_render=1; mach_pal=p; }

/* ================= commandes ================= */
static vector<SDL_GameController*> pads;
static void pads_scan(){ for(auto p:pads) SDL_GameControllerClose(p); pads.clear(); for(int i=0;i<SDL_NumJoysticks();i++) if(SDL_IsGameController(i)) if(auto p=SDL_GameControllerOpen(i)) pads.push_back(p); }
static u16 pad_bits(SDL_GameController*p){ u16 r=0; auto b=[&](int x){ return SDL_GameControllerGetButton(p,(SDL_GameControllerButton)x); }; int x=SDL_GameControllerGetAxis(p,SDL_CONTROLLER_AXIS_LEFTX),y=SDL_GameControllerGetAxis(p,SDL_CONTROLLER_AXIS_LEFTY);
  if(b(SDL_CONTROLLER_BUTTON_DPAD_UP)||y<-14000) r|=P_UP; if(b(SDL_CONTROLLER_BUTTON_DPAD_DOWN)||y>14000) r|=P_DOWN; if(b(SDL_CONTROLLER_BUTTON_DPAD_LEFT)||x<-14000) r|=P_LEFT; if(b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)||x>14000) r|=P_RIGHT;
  if(b(SDL_CONTROLLER_BUTTON_X)) r|=P_B; if(b(SDL_CONTROLLER_BUTTON_A)) r|=P_A; if(b(SDL_CONTROLLER_BUTTON_B)||b(SDL_CONTROLLER_BUTTON_Y)) r|=P_A|P_B; /* tir */ if(b(SDL_CONTROLLER_BUTTON_START)) r|=P_START; return r; }
static u16 hold[2]; /* touches deja tenues en quittant le menu : ignorees jusqu'au relachement */
static void read_input(){ const Uint8*k=SDL_GetKeyboardState(0); static const u16 m[8]={P_UP,P_DOWN,P_LEFT,P_RIGHT,P_B,P_A,P_A|P_B,P_START}; bool alt=SDL_GetModState()&KMOD_ALT; for(int p=0;p<2;p++){ u16 r=0; for(int b=0;b<8;b++) if(k[C.key[p][b]]&&!(alt&&b==7)) r|=m[b]; if(p<(int)pads.size()) r|=pad_bits(pads[p]); if((r&3)==3) r&=~3; if((r&12)==12) r&=~12; hold[p]&=r; pad_in[p]=r&~hold[p]; } }

/* ================= etat ================= */
static bool running=true,menu=true,started=false; static string toast; static Uint64 toast_t; static vector<u8> held; /* partie en pause pendant que la demo tourne */
static void say(const string&s){ toast=s; toast_t=SDL_GetTicks64(); }
static fs::path savp(){ return dir/"captain_hope.sav"; }
static void save_state(){ vector<u8> b(state_size()); state_save(b.data()); std::ofstream f(savp(),std::ios::binary); f.write((char*)b.data(),b.size()); f.close(); say(f?L("PARTIE SAUVEGARDÉE","GAME SAVED"):L("ÉCHEC DE LA SAUVEGARDE","SAVE FAILED")); }
static bool load_state(){ std::ifstream f(savp(),std::ios::binary); vector<u8> b((std::istreambuf_iterator<char>(f)),{}); if(b.empty()){ say(L("AUCUNE SAUVEGARDE","NO SAVED GAME")); return false; } if(!state_load(b.data(),b.size())){ say(L("SAUVEGARDE INCOMPATIBLE","INCOMPATIBLE SAVE")); return false; } say(L("PARTIE CHARGÉE","GAME LOADED")); return true; }

/* ================= accelerer et reculer ================= */
/* Un etat toutes les 2 images : le dernier en entier, les precedents en differences compressees. */
static struct Rewind { vector<u8> cur; std::deque<vector<u8>> d; size_t bytes=0; static const size_t CAP=96u<<20;
  void clear(){ cur.clear(); d.clear(); bytes=0; }
  void push(){ vector<u8> n((state_size()+7)&~(size_t)7); state_save(n.data()); if(cur.size()!=n.size()){ clear(); cur=n; return; } vector<u8> o; o.reserve(8192); const Uint64*a=(Uint64*)cur.data(),*b=(Uint64*)n.data(); size_t N=n.size()/8,i=0;
    while(i<N){ size_t z=i; while(z<N&&a[z]==b[z]&&z-i<65535) z++; size_t e=z; while(e<N&&a[e]!=b[e]&&e-z<65535) e++; unsigned short h[2]={(unsigned short)(z-i),(unsigned short)(e-z)}; o.insert(o.end(),(u8*)h,(u8*)h+4); for(size_t q=z;q<e;q++){ Uint64 x=a[q]^b[q]; o.insert(o.end(),(u8*)&x,(u8*)&x+8); } i=e; }
    bytes+=o.size(); d.push_back(std::move(o)); while(bytes>CAP&&!d.empty()){ bytes-=d.front().size(); d.pop_front(); } cur=n; }
  bool pop(){ if(cur.empty()) return false; state_load(cur.data(),state_size()); if(d.empty()) return false; vector<u8> o=std::move(d.back()); d.pop_back(); bytes-=o.size(); Uint64*a=(Uint64*)cur.data(); size_t i=0; for(size_t p=0;p+4<=o.size();){ unsigned short h[2]; memcpy(h,&o[p],4); p+=4; i+=h[0]; for(int q=0;q<h[1];q++){ Uint64 x; memcpy(&x,&o[p],8); p+=8; a[i++]^=x; } } return true; } } rew;
static const int FFM[3]={2,4,8};
static int speed_now(){ /* -1 reculer, 1 normal, 2/4/8 accelerer */ const Uint8*k=SDL_GetKeyboardState(0); bool f=k[C.xkey[0]],b=k[C.xkey[1]]; for(auto p:pads){ if(SDL_GameControllerGetAxis(p,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>12000) f=true; if(SDL_GameControllerGetAxis(p,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>12000) b=true; } return b?-1:f?FFM[C.ff]:1; }

/* ================= lanceur ================= */
#include "planche.h"
struct Item{ string name,val,help; std::function<void(int)> f; bool action=false; };
static int cat=0,sel=0; static bool inpanel=false; static int bind_p=-1,bind_b=-1; static bool dirty_disp=false;
static void cyc(int&v,int d,int n){ v=(v+d+n)%n; }
static double hz(){ return mach_pal?53203424.0/(3420*313):53693175.0/(3420*262); }
static string onoff(int v){ return v?L("OUI","ON"):L("NON","OFF"); }
static void boot_rom(){ /* demo et musique du lanceur */
  has_rom=true; memcpy(rom,rom0.data(),ROMTOP); mach_pal=0; snd_init(48000); machine_init(); for(int i=0;i<230;i++){ machine_frame(); snd_n=0; } song_init(); mach_pal=C.hz50; grab(); }
static void rom_error(int e){ say(e==ROM_SIZE?L("CE N'EST PAS LA BONNE ROM : TAILLE INCORRECTE","WRONG ROM: UNEXPECTED SIZE"):e==ROM_OTHER?L("CE N'EST PAS LA VERSION EUROPE DU JEU","THIS IS NOT THE EUROPE VERSION OF THE GAME"):L("FICHIER ILLISIBLE","UNREADABLE FILE")); }
static void add_rom(const string&u8name){ if(u8name.empty()) return; int e=read_rom(fs::u8path(u8name)); if(e){ rom_error(e); return; }
  std::error_code ec; if(!fs::exists(dir/"captain_hope.rom",ec)){ std::ofstream f(dir/"captain_hope.rom",std::ios::binary); f.write((char*)rom0.data(),rom0.size()); }
  if(!has_rom){ boot_rom(); cat=0; sel=0; inpanel=true; } say(L("ROM AJOUTÉE, BON JEU !","ROM ADDED, ENJOY!")); }
static void ask_rom(){ bool full=C.display==DI_FULL; if(full) SDL_SetWindowFullscreen(win,0); add_rom(open_rom_dialog(win,L("Choisissez votre ROM","Choose your ROM"))); if(full) apply_display(); }
static void go_play(bool fresh){ if(!has_rom) return; if(fresh||!started){ snd_init(48000); machine_init(); } else if(!held.empty()) state_load(held.data(),held.size()); if(fresh||!started) rew.clear(); held.clear(); started=true; menu=false; cfg_save(); if(adev) SDL_ClearQueuedAudio(adev); }
static vector<Item> items(){ vector<Item> v; string resn;
  switch(cat){
  case 0: if(!has_rom){ v.push_back({L("AJOUTER MA ROM","ADD MY ROM"),"",L("ENTRÉE pour choisir le fichier, ou glissez-le sur la fenêtre","ENTER to choose the file, or drop it on the window"),[](int){ ask_rom(); },true}); break; }
    if(started) v.push_back({L("REPRENDRE","RESUME"),"",L("Retourner à la partie en cours","Back to your game"),[](int){ go_play(false); },true});
    v.push_back({L("NOUVELLE PARTIE","NEW GAME"),"",L("1 ou 2 joueurs : à choisir sur l'écran titre","1 or 2 players: choose on the title screen"),[](int){ go_play(true); },true});
    v.push_back({L("CHARGER LA SAUVEGARDE","LOAD SAVED GAME"),"",L("Reprendre là où F8 a sauvegardé","Resume from the F8 save"),[](int){ vector<u8> b(state_size()); state_save(b.data()); if(load_state()){ held.clear(); started=true; menu=false; cfg_save(); } },true}); break;
  case 1: { int w,h; rsize(w,h); char t[32]; if(w) snprintf(t,32,"%dX%d%s",w,h,h>=2160||w>=3840?" 4K":""); else snprintf(t,32,"%s",L("AUTO","AUTO"));
    v.push_back({L("FORMAT","ASPECT"),C.aspect==0?L("ORIGINAL 4/3","ORIGINAL 4:3"):L("16/9 ÉTIRÉ","16:9 STRETCHED"),C.aspect==0?L("Les proportions de la console","The console's proportions"):L("Remplit l'écran, mais élargit l'image","Fills the screen but widens the picture"),[](int d){ cyc(C.aspect,d,2); dirty_disp=true; }});
    v.push_back({L("RÉSOLUTION","RESOLUTION"),t,L("AUTO utilise la résolution de l'écran","AUTO uses the screen resolution"),[](int d){ cyc(C.res,d,NRES); dirty_disp=true; }});
    v.push_back({L("ÉCRAN","SCREEN"),C.display==0?L("FENÊTRÉ","WINDOWED"):C.display==1?L("PLEIN ÉCRAN","FULLSCREEN"):L("PLEIN ÉCRAN FENÊTRÉ","BORDERLESS"),L("ALT + ENTRÉE bascule pendant le jeu","ALT + ENTER toggles while playing"),[](int d){ cyc(C.display,d,3); dirty_disp=true; }});
    v.push_back({L("IMAGES PAR SECONDE","FRAME RATE"),C.fps==0?L("ORIGINAL","ORIGINAL"):C.fps==1?"30 FPS":"60 FPS",C.fps==0?L("Comme la console, au centième près","Exactly like the console"):L("La vitesse du jeu ne change pas","The game speed stays the same"),[](int d){ cyc(C.fps,d,3); dirty_disp=true; }});
    v.push_back({L("PIXELS","PIXELS"),C.filter==0?L("ORIGINAUX","ORIGINAL"):L("NETS XBRZ","SHARP XBRZ"),C.filter==0?L("Pixels carrés et nets, comme à l'époque","Sharp square pixels, like back then"):L("Contours redessinés et nets, jusqu'en 4K","Redrawn sharp edges, up to 4K"),[](int d){ cyc(C.filter,d,2); }});
    v.push_back({L("COMPTEUR FPS","FPS COUNTER"),onoff(C.showfps),L("Affiché en bas à droite pendant le jeu","Shown at the bottom right while playing"),[](int){ C.showfps^=1; }}); break; }
  case 2: v.push_back({"GOD MODE",onoff(C.god),L("Les deux joueurs ne perdent plus d'énergie","Neither player loses energy"),[](int){ C.god^=1; }});
    v.push_back({L("CRÉDITS INFINIS","INFINITE CREDITS"),onoff(C.credits),L("Le compteur C= ne descend plus, pour les deux joueurs","The C= counter never drops, for both players"),[](int){ C.credits^=1; }});
    v.push_back({L("NIVEAU DE DÉPART","STARTING LEVEL"),C.level?std::to_string(C.level):L("NORMAL","NORMAL"),L("Pris en compte à la prochaine partie","Used by the next new game"),[](int d){ cyc(C.level,d,6); }});
    v.push_back({L("COUPS FATALS","ONE-HIT KILLS"),onoff(C.ko),L("Un seul coup suffit, même contre les boss","One hit is enough, even for bosses"),[](int){ C.ko^=1; }}); break;
  case 3: v.push_back({L("LANGUE","LANGUAGE"),C.french?"FRANÇAIS":"ENGLISH",L("Textes du lanceur. Le jeu reste en anglais","Launcher texts only"),[](int){ C.french^=1; }});
    v.push_back({L("VITESSE","SPEED"),C.hz50?"50 HZ":"60 HZ",C.hz50?L("Comme sur une console européenne, plus lent","Like a European console, slower"):L("Vitesse normale du jeu","Normal game speed"),[](int){ C.hz50^=1; mach_pal=C.hz50; }});
    v.push_back({L("AVANCE RAPIDE","FAST FORWARD"),"X"+std::to_string(FFM[C.ff]),L("Maintenez F pour accélérer et R pour reculer, ou les gâchettes de la manette.","Hold F to speed up and R to rewind, or use the gamepad triggers."),[](int d){ cyc(C.ff,d,3); }});
    v.push_back({L("VOLUME","VOLUME"),std::to_string(C.volume)+"%",L("Musique, voix et effets","Music, voices and effects"),[](int d){ C.volume=std::clamp(C.volume+d*10,0,100); }});
    v.push_back({L("MUSIQUE DU LANCEUR","LAUNCHER MUSIC"),C.mvol?std::to_string(C.mvol)+"%":L("NON","OFF"),L("La musique du premier niveau, en fond","First level music, in the background"),[](int d){ C.mvol=std::clamp(C.mvol+d*5,0,100); }}); break;
  case 4: { static const char*F[8]={"HAUT","BAS","GAUCHE","DROITE","ATTAQUE","SAUT","TIR","START"},*E[8]={"UP","DOWN","LEFT","RIGHT","ATTACK","JUMP","SHOT","START"};
    auto kname=[](int sc){ string kn=SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)sc)); if(kn.empty()) kn=SDL_GetScancodeName((SDL_Scancode)sc); if(kn=="Return") kn=L("Entrée","Enter"); else if(kn=="Backspace") kn=L("Retour arr.","Backspace"); else if(kn=="Space") kn=L("Espace","Space"); else if(C.french){ if(kn=="Up") kn="Haut"; else if(kn=="Down") kn="Bas"; else if(kn=="Left") kn="Gauche"; else if(kn=="Right") kn="Droite"; } return kn; };
    for(int p=0;p<2;p++){ for(int b=0;b<8;b++) v.push_back({string(p?"J2  ":"J1  ")+(C.french?F[b]:E[b]),bind_p==p&&bind_b==b?"...":kname(C.key[p][b]),L("Entrée, puis la nouvelle touche. Les manettes sont automatiques.","Enter, then the new key. Gamepads are automatic."),[p,b](int){ bind_p=p; bind_b=b; },true});
      v.push_back({p?L("RECULER","REWIND"):L("ACCÉLÉRER","FAST FORWARD"),bind_p==2&&bind_b==p?"...":kname(C.xkey[p]),p?L("À maintenir pendant le jeu. Manette : gâchette gauche.","Hold while playing. Gamepad: left trigger."):L("À maintenir pendant le jeu. Manette : gâchette droite.","Hold while playing. Gamepad: right trigger."),[p](int){ bind_p=2; bind_b=p; },true}); } break; }
  case 5: v.push_back({L("QUITTER LE JEU","QUIT GAME"),"",L("À bientôt","See you soon"),[](int){ running=false; },true}); }
  return v; }
static void act(int d,bool enter){ auto v=items(); if(sel<(int)v.size()){ auto it=v[sel]; if(it.action&&!enter) return; it.f(d?d:1); if(dirty_disp){ dirty_disp=false; apply_display(); } apply_cheats(); cfg_save(); } }
static void nav(int k,bool enter=false){ /* 0 haut 1 bas 2 gauche 3 droite 4 valider 5 retour */ (void)enter; int n=items().size();
  static const int go[6][4]={{0,5,0,1},{1,3,0,2},{2,4,1,2},{1,5,0,4},{2,5,3,4},{3,5,0,5}};   /* voisines de chaque case : haut, bas, gauche, droite */
  if(!inpanel){ if(k<4) cat=go[cat][k]; else if(k==4) inpanel=true; else if(started) go_play(false); sel=0; }
  else if(cat==4&&(k==2||k==3)){ sel=(sel+9)%18; }
  else if(k==0) cyc(sel,-1,n); else if(k==1) cyc(sel,1,n); else if(k==5) inpanel=false; else if(k==4) act(1,true); else { if(items()[sel].action){ if(k==2) inpanel=false; } else act(k==2?-1:1,false); } }

/* Image des cases : celle du joueur (fond.jpg, .png ou .bmp a cote du programme, ou glissee sur la fenetre), sinon l'equipe de Captain Hope.
   Une version nette pour la case choisie, une version un peu floue derriere les menus. */
static SDL_Texture*tart[2]; static const char*const BGX[]={"jpg","jpeg","png","bmp"};
static bool art_load(const u8*b,size_t n){ int w,h,c; if(!n||!stbi_info_from_memory(b,n,&w,&h,&c)||w<16||h<16||(long long)w*h>100000000) return false; u8*d=stbi_load_from_memory(b,n,&w,&h,&c,3); if(!d) return false;
  double cw=w,ch=w*9/16.; if(ch>h){ ch=h; cw=h*16/9.; } double ox=(w-cw)/2,oy=(h-ch)/2;
  for(int z=0;z<2;z++){ int W=z?960:1920,H=z?540:1080; vector<float> a((size_t)W*H*3),t; for(int y=0;y<H;y++) for(int x=0;x<W;x++){ int x0=std::min(w-1,(int)(ox+x*cw/W)),x1=std::clamp((int)(ox+(x+1)*cw/W),x0+1,w),y0=std::min(h-1,(int)(oy+y*ch/H)),y1=std::clamp((int)(oy+(y+1)*ch/H),y0+1,h); double s[3]={0,0,0}; for(int j=y0;j<y1;j++) for(int i=x0;i<x1;i++) for(int k=0;k<3;k++) s[k]+=d[((size_t)j*w+i)*3+k]; for(int k=0;k<3;k++) a[((size_t)y*W+x)*3+k]=s[k]/((x1-x0)*(y1-y0)); }
    if(z){ const int R=6; float g[2*R+1],gs=0; for(int i=-R;i<=R;i++) gs+=g[i+R]=expf(-i*i/(2*2.f*2.f)); t.resize(a.size()); for(int pass=0;pass<2;pass++){ for(int y=0;y<H;y++) for(int x=0;x<W;x++) for(int k=0;k<3;k++){ float s=0; for(int i=-R;i<=R;i++){ int X=pass?x:std::clamp(x+i,0,W-1),Y=pass?std::clamp(y+i,0,H-1):y; s+=g[i+R]*a[((size_t)Y*W+X)*3+k]; } t[((size_t)y*W+x)*3+k]=s/gs; } a.swap(t); } }
    vector<u32> p((size_t)W*H); for(size_t i=0;i<p.size();i++) p[i]=0xFF000000u|(u32)a[i*3]<<16|(u32)a[i*3+1]<<8|(u32)a[i*3+2];
    if(tart[z]) SDL_DestroyTexture(tart[z]); tart[z]=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,W,H); if(tart[z]){ SDL_UpdateTexture(tart[z],0,p.data(),W*4); SDL_SetTextureScaleMode(tart[z],SDL_ScaleModeLinear); } }
  stbi_image_free(d); return true; }
static bool bg_read(const fs::path&p){ std::ifstream f(p,std::ios::binary); if(!f) return false; vector<char> b((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>()); return art_load((u8*)b.data(),b.size()); }
static void bg_find(){ for(auto&q:{dir,prog}) for(auto x:BGX) if(bg_read(q/(string("fond.")+x))) return; art_load(IMG_FOND,sizeof IMG_FOND); }
static bool bg_drop(const string&n){ fs::path p=fs::u8path(n); string x=p.extension().u8string(); for(char&c:x) c=tolower(c); bool im=false; for(auto q:BGX) if(x==string(".")+q) im=true; if(!im) return false;
  if(!bg_read(p)){ say(L("Image illisible","Unreadable image")); return true; }
  std::error_code ec; fs::path o=dir/("fond"+x); if(!fs::equivalent(p,o,ec)){ ec.clear(); fs::copy_file(p,o,fs::copy_options::overwrite_existing,ec); if(!ec) for(auto q:BGX) if(x!=string(".")+q){ std::error_code e2; fs::remove(dir/(string("fond.")+q),e2); } } say(L("Image des cases changée","Picture changed")); return true; }

static const Poly CASES[6]={{{30,270},{846,242},{750,822},{30,822}},{{866,241},{1226,229},{1186,424},{834,440}},{{1246,228},{1570,217},{1570,408},{1206,423}},{{831,460},{1130,446},{1096,640},{799,640}},{{1150,445},{1570,428},{1570,640},{1116,640}},{{796,660},{1570,660},{1570,822},{769,822}}};
static const Poly PAGE={{30,26},{1570,26},{1570,822},{30,822}}; static const u32 INK=0x0A0818;
static float fa[6],op,jolt; /* case choisie, ouverture de la page, sursaut */
static const TS T_ON(float z){ return {0,z,0xFFF8C0,0xFFB020,z*.05f,0xC01C30,z*.045f,INK,z*.06f}; } static const TS T_OFF(float z){ return {0,z,0xFFFFFF,0xE4E8FF,z*.075f,INK,0,0,z*.05f}; }
static void art(const Poly&p,int z,u32 tint){ if(!tart[z]){ fill(p,0x30388C); return; } fan(p,[=](Pt){ return rgba(tint); },tart[z],[](Pt q){ return Pt{q.x/1600,q.y/900}; }); }
static bool screen(const Poly&p,u32 tint){ /* l'image du jeu dans une case */ if(!has_rom||frame.empty()) return false; float x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(auto q:p){ x0=std::min(x0,q.x); x1=std::max(x1,q.x); y0=std::min(y0,q.y); y1=std::max(y1,q.y); } float w=x1-x0,h=y1-y0; if(w*3/4>h) h=w*3/4; else w=h*4/3; float cx=(x0+x1)/2,cy=(y0+y1)/2; int k=std::clamp((int)ceil(h*GS/fh),2,6); SDL_Texture*t=game_tex(k); if(!t) return false; SDL_SetTextureScaleMode(t,SDL_ScaleModeLinear); fan(p,[=](Pt){ return rgba(tint); },t,[=](Pt q){ return Pt{(q.x-cx)/w+.5f,(q.y-cy)/h+.5f}; }); return true; }
static void shade(const Poly&p,int a){ fan(p,[&](Pt q){ return rgba(0x0A0818,q.y>(p[0].y+p[3].y)/2?a:0); }); }
static void rays(const Poly&p,Pt c,int n,u32 a,u32 b,float turn){ vector<Pt> e; for(size_t i=0;i<p.size();i++) for(int k=0;k<90;k++){ float t=k/90.f; Pt q=p[(i+1)%p.size()]; e.push_back({p[i].x+(q.x-p[i].x)*t,p[i].y+(q.y-p[i].y)*t}); } vector<SDL_Vertex> v; vector<int> ix; for(size_t i=0;i<e.size();i++){ Pt q=e[i],w=e[(i+1)%e.size()]; float an=atan2f((q.y+w.y)/2-c.y,(q.x+w.x)/2-c.x)/6.2831853f+1+turn; SDL_Color k=rgba(((int)floorf(an*n*2)&1)?a:b); int z=v.size(); v.push_back({pp(c),k,{0,0}}); v.push_back({pp(q),k,{0,0}}); v.push_back({pp(w),k,{0,0}}); for(int u=0;u<3;u++) ix.push_back(z+u); } geo(v,ix); }
static void burst(Pt c,float R,u32 col,float turn){ Poly p{c},o; for(int i=0;i<=28;i++){ float a=(i%28)*6.2831853f/28+turn,r=(i&1)?R*.72f:R*(1+.09f*((i%28)*7%5-2)); Pt q{c.x+cosf(a)*r*1.25f,c.y+sinf(a)*r}; p.push_back(q); if(i<28) o.push_back(q); } Poly s=p; for(auto&q:s){ q.x+=10; q.y+=10; } fill(s,INK); fill(p,col); outline(o,6,INK); }
static void bulle(float x,float y,float w,float h,u32 c,float ang=0){ Poly s=rpoly(x+7,y+7,w,h,ang),p=rpoly(x,y,w,h,ang); fill(s,INK); fill(p,c); outline(p,5,INK); }
struct Row{ float x,y,w,h; }; static Row rowr(int i,int n){ if(cat==4) return {i<9?392.f:986.f,64.f+i%9*82,560,64}; float y0=(848-n*90)/2.f+4; if(cat==0&&!has_rom) y0=70; return {430,y0+i*90,cat==0&&has_rom?560.f:1090.f,72}; }
static void home(double t,float dim){ u32 D=lerpc(0xFFFFFF,0x606070,dim); (void)D;
  Poly ti={{30,26},{1570,26},{1570,197},{30,250}}; rays(ti,{800,150},22,0xE83040,0xC41C34,(float)fmod(t*.012,1)); outline(ti,8,INK);
  bulle(54,44,150,50,0xFFFFFF,-3); txt("N° 1",129,48,{0,42,INK,INK},1,-3); { string v="VERSION PC 1.4"; bulle(1316,44,232,50,0xFFD850,2); txt(v,1432,50,{0,38,INK,INK},1,2); }
  txt("CAPTAIN HOPE",800,30,{0,178,0xFFF8C0,0xFFA818,7,0xC01C30,7,INK,12},1,-1.9f);
  static const char*F[6]={"JOUER","AFFICHAGE","CHEATS","OPTIONS","COMMANDES","QUITTER"},*E[6]={"PLAY","DISPLAY","CHEATS","OPTIONS","CONTROLS","QUIT"}; static const Pt A[6]={{70,660},{862,352},{1236,336},{828,560},{1146,558},{800,738}};
  for(int pass=0;pass<2;pass++) for(int i=0;i<6;i++){ if((i==cat)!=(pass==1)) continue; float f=fa[i]; Poly p=grow(CASES[i],1+.022f*f+(i==cat?jolt*.02f:0)); u32 tint=lerpc(0xA8ACC4,0xFFFFFF,f); if(f>.02f){ Poly s=p; for(auto&q:s){ q.x+=10*f; q.y+=10*f; } fill(s,INK,(int)(200*f)); }
    static float dark=1; if(i==0&&!frame.empty()){ Uint64 l=0; for(size_t q=0;q<frame.size();q+=37) l+=(frame[q]>>8&255)+(frame[q]&255); bool sombre=l*37/frame.size()<40; dark+=((sombre?1.f:0.f)-dark)*.06f; } /* ecran noir de la demo : l'image a la place */
    if(i!=0||!screen(p,tint)) art(p,f>.5f?0:1,tint); if(i==0&&dark>.02f&&tart[0]){ SDL_SetTextureBlendMode(tart[0],SDL_BLENDMODE_BLEND); fan(p,[=](Pt){ return rgba(tint,(int)(dark*255)); },tart[0],[](Pt q){ return Pt{.36f+q.x/1600*.62f,.1f+(q.y-242)/900*.95f}; }); } shade(p,120); if(f>.02f) outline(p,20*f,0xFFD850); outline(p,8,INK);
    float z=i==0?136:66; string n=C.french?F[i]:E[i]; float zoom=1+.03f*f*(float)sin(t*5); txt(n,A[i].x,A[i].y-(i==0?30:0)-6*f,i==cat?T_ON(z):T_OFF(z),0,-4,zoom); } }
static void detail(double t){ auto v=items(); int n=v.size(); float e=std::clamp((op-.45f)/.55f,0.f,1.f); e=1-(1-e)*(1-e); float slide=(1-e)*260; if(op<.45f) return;
  static const char*F[6]={"JOUER","AFFICHAGE","CHEATS","OPTIONS","COMMANDES","QUITTER"},*E[6]={"PLAY","DISPLAY","CHEATS","OPTIONS","CONTROLS","QUIT"}; string ti=C.french?F[cat]:E[cat]; float z=std::min(78.f,250/std::max(1.f,tw(ti,0,1)));
  burst({226,430},138*(.6f+.4f*e),0xE83040,(float)sin(t*.6)*.05f); txt(ti,226,430-z*.55f,T_ON(z),1,-7,1+.02f*(float)sin(t*4)); txt(L("ÉCHAP : RETOUR","ESC: BACK"),226,626,{1,26,0xFFFFFF,0xFFFFFF,4,INK},1);
  if(cat==0&&has_rom){ Poly s={{1040,150},{1540,132},{1524,520},{1026,532}}; Poly o=s; for(auto&q:o){ q.x+=10+slide; q.y+=10; } for(auto&q:s) q.x+=slide; fill(o,INK); screen(s,0xFFFFFF); outline(s,8,INK);
    const char*h[4][2]={{"F8","sauvegarder"},{"F9","charger"},{"F","maintenir pour accélérer"},{"R","maintenir pour reculer"}},*he[4]={"save","load","hold to speed up","hold to rewind"}; string x0=SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)C.xkey[0])),x1=SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)C.xkey[1]));
    for(int i=0;i<4;i++){ string k=i==2?x0:i==3?x1:h[i][0]; txt(k,1052+slide,560+i*46,{0,38,0xFFF8C0,0xFFB020,4,INK}); txt(C.french?h[i][1]:he[i],1052+std::max(70.f,tw(k,0,38)+18)+slide,564+i*46,{1,30,0xFFFFFF,0xFFFFFF,4,INK}); }
    char pt[64]; snprintf(pt,64,"%s : %d",L("Manettes","Gamepads"),(int)pads.size()); txt(pt,1052+slide,752,{1,30,0xFFE890,0xFFE890,4,INK}); }
  for(int i=0;i<n;i++){ Row r=rowr(i,n); bool on=i==sel; float x=r.x+slide*(1+i*.12f)-(on?16:0),big=cat==4?34:44; float ty=r.y+(r.h-big)/2-big*.05f;
    if(on&&cat!=4){ Poly q={{x+4,r.y+r.h*.25f},{x-46,r.y+r.h*.62f},{x+4,r.y+r.h*.72f}}; fill(q,0xFFE060); seg(q[0],q[1],5,INK); seg(q[1],q[2],5,INK); }
    bulle(x,r.y,r.w,r.h,on?0xFFE060:0xFFFDF4); if(on&&cat!=4) fill(rpoly(x-1,r.y+r.h*.3f,8,r.h*.38f),0xFFE060);
    txt(v[i].name,x+24,ty,{0,big,INK,INK}); if(!v[i].val.empty()){ float rx=x+r.w-(v[i].action?22:58); bool ar=on&&!v[i].action; txt(v[i].val,rx,ty,{0,big,on?0xC01C30u:0x2C48B8u,on?0xC01C30u:0x2C48B8u},2); if(ar){ float w=tw(v[i].val,0,big),m=r.y+r.h/2,k=4*(float)fabs(sin(t*5)); fill({{rx-w-20-k,m-13},{rx-w-20-k,m+13},{rx-w-40-k,m}},INK); fill({{rx+16+k,m-13},{rx+36+k,m},{rx+16+k,m+13}},INK); } } }
  if(cat==0&&!has_rom){ const char*tf[]={"Aucun jeu n'est fourni : il faut votre propre ROM.","","Captain America and the Avengers, version Europe, Mega Drive","Fichier de 1024 Ko : .md, .bin, .gen ou .smd","","Elle sera copiée à côté du programme et demandée une seule fois."},*te[]={"No game is included: you need your own ROM.","","Captain America and the Avengers, Europe version, Mega Drive","1024 KB file: .md, .bin, .gen or .smd","","It is copied next to the program and asked for only once."}; bulle(430+slide,210,1090,330,0xFFFFFF); for(int i=0;i<6;i++) txt(C.french?tf[i]:te[i],462+slide,234+i*46,{1,34,i==2||i==3?0xC01C30u:INK,i==2||i==3?0xC01C30u:INK}); } }
static void draw_menu(double t,double dt,int W,int H){ page_set(W,H); auto ease=[&](float&v,float to,float sp){ v+=(to-v)*(1-expf(-sp*(float)dt)); if(fabsf(v-to)<.002f) v=to; }; for(int i=0;i<6;i++) ease(fa[i],i==cat?1:0,14); ease(op,inpanel?1:0,11); static int pc=-1; if(pc!=cat){ pc=cat; jolt=1; } ease(jolt,0,9);
  SDL_SetRenderDrawColor(ren,0xF6,0xEE,0xDC,255); SDL_RenderClear(ren); if(op<.995f) home(t,op);
  if(op>.01f){ Poly p; float e=op*op*(3-2*op); for(int i=0;i<4;i++) p.push_back({CASES[cat][i].x+(PAGE[i].x-CASES[cat][i].x)*e,CASES[cat][i].y+(PAGE[i].y-CASES[cat][i].y)*e}); art(p,1,0xFFFFFF); fill(p,0x101840,(int)(120*e)); outline(p,8,INK); detail(t); }
  auto v=items(); string h=bind_p>=0?L("Appuyez sur la nouvelle touche, ou Échap pour annuler.","Press the new key, or Esc to cancel."):(inpanel&&sel<(int)v.size())?v[sel].help:L("Flèches, souris ou manette pour choisir une case. Entrée pour l'ouvrir.","Arrows, mouse or gamepad to pick a panel. Enter to open it."); if(!toast.empty()&&SDL_GetTicks64()-toast_t<2500) h=toast;
  Poly b={{30,840},{1570,840},{1570,886},{30,886}}; fill(b,0xFFD850); outline(b,6,INK); txt(h,800,845,{1,33,INK,INK},1); txt_gc(false); }
static void mouse_menu(int px,int py,bool click){ Pt q{(float)((px-GX)/GS),(float)((py-GY)/GS)}; if(!inpanel){ for(int i=0;i<6;i++) if(inside(CASES[i],q)){ if(cat!=i){ cat=i; sel=0; } if(click){ inpanel=true; sel=0; } return; } return; }
  auto v=items(); int n=v.size(); for(int i=0;i<n;i++){ Row r=rowr(i,n); if(q.x>=r.x&&q.x<r.x+r.w&&q.y>=r.y&&q.y<r.y+r.h){ sel=i; if(click) act(v[i].action||q.x>r.x+r.w-58-tw(v[i].val,0,44)/2?1:-1,true); return; } } if(click&&q.x<380) inpanel=false; }

/* ================= principal ================= */
static void overlay(double fps,int sp,int W,int H){ page_set(W,H); SDL_Rect d=fit(W,H); float r=(float)((d.x+d.w-GX)/GS)-26,b=(float)((d.y+d.h-GY)/GS),y=(float)((d.y-GY)/GS)+136;
  if(C.showfps){ char t[16]; snprintf(t,16,"%d",(int)lround(fps)); txt(t,r,b-66,{0,46,0xFFF8C0,0xFFB020,5,INK},2); }
  if(sp!=1){ string s=sp<0?L("RETOUR","REWIND"):"X"+std::to_string(sp); txt(s,r-72,y,{0,54,0xFFFFFF,0xFFFFFF,5,INK},2); for(int i=0;i<2;i++){ float x=r-58+i*28; Poly p=sp<0?Poly{{x+26,y+12},{x+26,y+48},{x,y+30}}:Poly{{x,y+12},{x+26,y+30},{x,y+48}}; fill(p,0xFFD850); outline(p,5,INK); } }
  if(!toast.empty()&&SDL_GetTicks64()-toast_t<1800){ float w=tw(toast,0,44)+60; bulle(800-w/2,b-120,w,66,0xFFD850,-1); txt(toast,800,b-112,{0,44,INK,INK},1,-1); } txt_gc(false); }
static void to_menu(){ menu=true; cat=0; sel=0; inpanel=true; SDL_ShowCursor(SDL_ENABLE); if(adev) SDL_ClearQueuedAudio(adev); }
static void toggle_full(){ C.display=C.display==DI_WIN?DI_BORDER:DI_WIN; apply_display(); cfg_save(); }
int main(int argc,char**argv){
  SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS,"permonitorv2"); SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS,"0"); SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"0");
  if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER)&&SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)){ SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Captain Hope",SDL_GetError(),0); return 1; }
  if(char*b=SDL_GetBasePath()){ dir=fs::u8path(b); if(!dir.has_filename()) dir=dir.parent_path(); SDL_free(b); } else dir=fs::current_path();
  /* --rom=FICHIER --data=DOSSIER --jouer : pour les autres lanceurs (voir recomplauncher.json) */
  prog=dir; bool direct=false; string romarg; auto opt=[&](int&i,const char*n,string&o){ size_t k=strlen(n); if(strncmp(argv[i],n,k)) return false; if(argv[i][k]=='='){ o=argv[i]+k+1; return true; } if(!argv[i][k]&&i+1<argc){ o=argv[++i]; return true; } return false; };
  for(int i=1;i<argc;i++){ string d; if(!strcmp(argv[i],"--jouer")) direct=true; else if(opt(i,"--rom",romarg)){} else if(opt(i,"--data",d)&&!d.empty()){ std::error_code ec; fs::path q=fs::absolute(fs::u8path(d),ec); fs::create_directories(q,ec); if(fs::is_directory(q,ec)) dir=q; } }
  cfg_load(); int romerr=romarg.empty()?ROM_READ:read_rom(fs::u8path(romarg)); bool found=romerr==ROM_OK||find_rom(); mach_pal=C.hz50;
  win=SDL_CreateWindow("Captain Hope",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI); SDL_SetHint(SDL_HINT_RENDER_BATCHING,"1");
  ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_TARGETTEXTURE|SDL_RENDERER_PRESENTVSYNC); if(!ren) ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE|SDL_RENDERER_TARGETTEXTURE); if(!ren){ SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Captain Hope",SDL_GetError(),0); return 1; }
  SDL_AudioSpec w{},g; w.freq=48000; w.format=AUDIO_S16SYS; w.channels=2; w.samples=512; adev=SDL_OpenAudioDevice(0,0,&w,&g,0); if(adev) SDL_PauseAudioDevice(adev,0);
  bg_find(); pool.init(); pads_scan(); apply_cheats(); fonts_init(); if(found) boot_rom(); else { inpanel=true; op=1; vid_w=256; grab(); if(!romarg.empty()) rom_error(romerr); } apply_display(); if(direct) go_play(true);
  double freq=(double)SDL_GetPerformanceFrequency(), last=SDL_GetPerformanceCounter()/freq, acc=0, fpst=last,fps=0,mt=0; int fpsn=0,skip=0; u16 opad=0; double rep=0; bool lastmenu=!menu;
  while(running){
    SDL_Event e; while(SDL_PollEvent(&e)){
      if(e.type==SDL_QUIT) running=false;
      else if(e.type==SDL_DROPFILE){ if(menu&&!bg_drop(e.drop.file)&&!has_rom) add_rom(e.drop.file); SDL_free(e.drop.file); }
      else if(e.type==SDL_CONTROLLERDEVICEADDED||e.type==SDL_CONTROLLERDEVICEREMOVED) pads_scan();
      else if(e.type==SDL_CONTROLLERBUTTONDOWN){ int b=e.cbutton.button;
        if(menu){ if(b==SDL_CONTROLLER_BUTTON_A||b==SDL_CONTROLLER_BUTTON_START) nav(4); else if(b==SDL_CONTROLLER_BUTTON_B) nav(5); }
        else if(b==SDL_CONTROLLER_BUTTON_GUIDE||b==SDL_CONTROLLER_BUTTON_BACK) to_menu(); }
      else if(e.type==SDL_KEYDOWN){ int k=e.key.keysym.scancode; bool alt=e.key.keysym.mod&KMOD_ALT;
        if(bind_p>=0){ if(!e.key.repeat){ bool reserved=(k>=SDL_SCANCODE_F1&&k<=SDL_SCANCODE_F12); if(k!=SDL_SCANCODE_ESCAPE&&!reserved){ for(auto&P:C.key) for(int&q:P) if(q==k) q=bind_p<2?C.key[bind_p][bind_b]:C.xkey[bind_b]; for(int&q:C.xkey) if(q==k) q=bind_p<2?C.key[bind_p][bind_b]:C.xkey[bind_b]; (bind_p<2?C.key[bind_p][bind_b]:C.xkey[bind_b])=k; cfg_save(); } if(!reserved) bind_p=-1; } }
        else if(alt&&(k==SDL_SCANCODE_RETURN||k==SDL_SCANCODE_KP_ENTER)){ if(!e.key.repeat) toggle_full(); }
        else if(menu){ switch(k){ case SDL_SCANCODE_UP: nav(0); break; case SDL_SCANCODE_DOWN: nav(1); break; case SDL_SCANCODE_LEFT: nav(2); break; case SDL_SCANCODE_RIGHT: nav(3); break; case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: if(!e.key.repeat) nav(4); break; case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_BACKSPACE: if(!e.key.repeat) nav(5); break; case SDL_SCANCODE_F9: { if(!has_rom) break; vector<u8> b(state_size()); if(load_state()){ held.clear(); started=true; menu=false; } break; } } }
        else if(!e.key.repeat){ if(k==SDL_SCANCODE_ESCAPE) to_menu(); else if(k==SDL_SCANCODE_F8) save_state(); else if(k==SDL_SCANCODE_F9) load_state(); } }
      else if(menu&&bind_p<0&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN)){ int ww,wh,W,H; SDL_GetWindowSize(win,&ww,&wh); SDL_GetRendererOutputSize(ren,&W,&H); bool cl=e.type==SDL_MOUSEBUTTONDOWN; if(cl&&e.button.button==SDL_BUTTON_RIGHT) nav(5); else if(!cl||e.button.button==1) mouse_menu((cl?e.button.x:e.motion.x)*W/std::max(1,ww),(cl?e.button.y:e.motion.y)*H/std::max(1,wh),cl); } }
    double now=SDL_GetPerformanceCounter()/freq,dt=std::min(now-last,.1); last=now; mt+=dt;
    if(menu!=lastmenu){ SDL_ShowCursor(menu?SDL_ENABLE:SDL_DISABLE); lastmenu=menu; acc=0; hold[0]=hold[1]=0xFFFF; if(adev) SDL_ClearQueuedAudio(adev); }
    if(menu&&!pads.empty()){ u16 a=0; for(auto p:pads) a|=pad_bits(p); a&=15; if(a!=opad){ rep=mt+.35; for(int i=0;i<4;i++) if((a&~opad)>>i&1) nav(i); opad=a; } else if(a&&mt>rep){ rep=mt+.1; for(int i=0;i<4;i++) if(a>>i&1) nav(i); } } else opad=0xF;
    static int psp=1; int sp=menu?1:speed_now(); if(sp!=psp){ psp=sp; if(adev) SDL_ClearQueuedAudio(adev); } sndmul=sp>1?sp:1;
    acc+=dt*(C.fps==FR_60&&!mach_pal?60.0:hz())*sndmul; bool fresh=false; int steps=0; bool sim=has_rom&&(!menu||!started);
    static double macc=0; if(has_rom&&menu&&C.mvol){ macc+=dt*53693175.0/(3420*262); if(macc>6) macc=6; bool foc=SDL_GetWindowFlags(win)&SDL_WINDOW_INPUT_FOCUS; while(macc>=1){ macc-=1; song_step(!foc); } } else macc=0;
    if(!sim) acc=0;
    int lim=sp>1?sp*3:4; static int rc=0;
    while(acc>=1&&steps<lim){ acc-=1; steps++; vid_render=acc<1||steps==lim;
      if(sp<0){ bool more=rew.pop(); pad_in[0]=pad_in[1]=0; vid_render=1; machine_frame(); snd_n=0; if(!more) acc=0; fresh=true; continue; }   /* image rejouee sans le son ; on reprend de la */
      if(menu) pad_in[0]=pad_in[1]=0; else { read_input(); if((rc^=1)) rew.push(); } machine_frame(); audio_push(menu,sp>1?55:100); fresh=true; }
    if(steps==lim) acc=0;
    if(menu){ if(fresh) grab(); int W,H; SDL_GetRendererOutputSize(ren,&W,&H); draw_menu(mt,dt,W,H); SDL_RenderPresent(ren); SDL_Delay(2); continue; }
    bool show=fresh; if(C.fps==FR_30&&fresh){ skip^=1; show=skip; }
    if(show){ grab(); int W,H,rw,rh; SDL_GetRendererOutputSize(ren,&W,&H); rsize(rw,rh); if(rw<W||rh<H) rw=0; /* jamais moins fin que l'ecran */
      SDL_SetRenderDrawColor(ren,0,0,0,255); if(rw&&(rw!=W||rh!=H)){ tex(trt,trw,trh,rw,rh,SDL_TEXTUREACCESS_TARGET,true); SDL_SetRenderTarget(ren,trt); SDL_RenderClear(ren); draw_game(rw,rh); SDL_SetRenderTarget(ren,0); SDL_RenderClear(ren); SDL_Rect d=fit(W,H); SDL_RenderCopy(ren,trt,0,&d); }
      else { SDL_RenderClear(ren); draw_game(W,H); } overlay(fps,sp,W,H); SDL_RenderPresent(ren); fpsn++; }
    else SDL_Delay(1);
    if(now-fpst>=.5){ fps=fpsn/(now-fpst); fpsn=0; fpst=now; } }
  cfg_save(); pool.stop(); SDL_Quit(); return 0; }
