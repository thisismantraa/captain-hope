#include "machine.h"
#include "../third/ymfm/ymfm_opn.h"
#include <cstring>
#include <vector>
struct Intf: ymfm::ymfm_interface {
  s32 timer[2]={-1,-1}; s32 busy=0;
  void ymfm_set_timer(uint32_t t,int32_t d) override { timer[t]=d<0?-1:d/144; }
  void ymfm_set_busy_end(uint32_t c) override { busy=c/144; }
  bool ymfm_is_busy() override { return busy>0; }
  void tick(){ if(busy>0) busy--; for(int i=0;i<2;i++) if(timer[i]>=0&&--timer[i]<=0){ timer[i]=-1; m_engine->engine_timer_expired(i); } }
};
static Intf intf; static ymfm::ym2612 ym(intf);
static struct Psg { u16 per[4]; u8 vol[4], latch, noise, out[4]; s32 cnt[4]; u16 lfsr; } P;
static struct { double pos,acc; s32 yl,yr; double lpl,lpr,hpl,hpr,inl,inr,psgacc; int psgn; } R_;
static double step; s16 snd_buf[8192*2]; int snd_n;
static const double YMR=53693175.0/7/144, LINES=262*(53693175.0/3420/262);
void snd_init(int rate){ ym.reset(); std::memset(&P,0,sizeof P); for(int i=0;i<4;i++) P.vol[i]=15; P.lfsr=0x8000; std::memset(&R_,0,sizeof R_); step=YMR/rate; intf.timer[0]=intf.timer[1]=-1; intf.busy=0; }
void snd_ym_w(int p,u8 v){ ym.write(p,v); }
u8 snd_ym_r(void){ return ym.read_status(); }
void snd_psg_w(u8 v){
  if(v&0x80) P.latch=(v>>4)&7; int c=P.latch>>1;
  if(P.latch&1) P.vol[c]=v&15;
  else if(c==3){ P.noise=v&7; P.lfsr=0x8000; }
  else if(v&0x80) P.per[c]=(P.per[c]&0x3F0)|(v&15); else P.per[c]=(P.per[c]&15)|((v&63)<<4); }
static double psg_tick(){ /* une periode = 16 cycles Z80 */
  static const double vt[16]={1,.794,.631,.501,.398,.316,.251,.2,.158,.126,.1,.079,.063,.05,.04,0}; double s=0;
  for(int i=0;i<3;i++){ if(--P.cnt[i]<=0){ P.cnt[i]=P.per[i]?P.per[i]:1; P.out[i]^=1; } s+=((P.per[i]<2)?0.5:(P.out[i]?1.0:0.0))*vt[P.vol[i]]; }
  if(--P.cnt[3]<=0){ int n=P.noise&3; P.cnt[3]=n==3?(P.per[2]?P.per[2]:1):16<<n; P.out[3]^=1; if(P.out[3]){ int b=(P.noise&4)?((P.lfsr^(P.lfsr>>3))&1):(P.lfsr&1); P.lfsr=(P.lfsr>>1)|(b<<15); } }
  return s+((P.lfsr&1)?vt[P.vol[3]]:0); }
void snd_line(void){
  /* 3420/7/144 echantillons YM par ligne, 14.25 pas PSG */
  static ymfm::ym2612::output_data o; double n=R_.acc+3420.0/7/144;
  while(n>=1){ n-=1; ym.generate(&o,1); intf.tick();
    R_.psgacc+=1008.0/240; double ps=0; int k=0; while(R_.psgacc>=1){ R_.psgacc-=1; ps+=psg_tick(); k++; } if(k) ps/=k;
    double l=o.data[0]*1.4+ps*3000, r=o.data[1]*1.4+ps*3000;
    /* filtre passe-bas doux comme la sortie de la console, puis reechantillonnage lineaire */
    double pl=R_.lpl,pr=R_.lpr; R_.lpl+=(l-R_.lpl)*0.55; R_.lpr+=(r-R_.lpr)*0.55;
    R_.pos-=1; while(R_.pos<0){ double f=1+R_.pos; if(f<0) f=0; double a=pl+(R_.lpl-pl)*f,b=pr+(R_.lpr-pr)*f;
      R_.hpl=0.9985*(R_.hpl+a-R_.inl); R_.inl=a; R_.hpr=0.9985*(R_.hpr+b-R_.inr); R_.inr=b; a=R_.hpl; b=R_.hpr;
      auto cl=[](double x){ return (s16)(x>32767?32767:x<-32768?-32768:x); };
      if(snd_n<8192){ snd_buf[snd_n*2]=cl(a); snd_buf[snd_n*2+1]=cl(b); snd_n++; }
      R_.pos+=step; } }
  R_.acc=n; }
size_t snd_state(u8*b,int save){
  static std::vector<u8> v; if(save){ v.clear(); ymfm::ymfm_saved_state st(v,true); ym.save_restore(st); }
  size_t yn=v.size(), n=yn+sizeof P+sizeof R_+sizeof intf.timer+4;
  if(!b) return n;
  if(!save){ v.assign(b,b+yn); ymfm::ymfm_saved_state st(v,false); ym.save_restore(st); } else std::memcpy(b,v.data(),yn);
  b+=yn; auto io=[&](void*p,size_t k){ if(save) std::memcpy(b,p,k); else std::memcpy(p,b,k); b+=k; };
  io(&P,sizeof P); io(&R_,sizeof R_); io(intf.timer,sizeof intf.timer); io(&intf.busy,4); return n; }
extern "C" void snd_set_speed(double k){ static double base=0; if(base==0) base=YMR/48000; step=base*k; }
