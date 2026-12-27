/* Dessin du lanceur : une planche de bande dessinee, en unites 1600x900, nette a toutes les tailles.
   Polices : Bangers (titres) et Comic Neue (textes), licence OFL. */
#pragma once
#include <map>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../third/stb_truetype.h"
#pragma GCC diagnostic pop
#include "ressources.h"
struct Pt{ float x,y; }; typedef vector<Pt> Poly;
static double GS=1,GX=0,GY=0;                                    /* echelle et decalage de la page */
static SDL_Color rgba(u32 c,int a=255){ return {(Uint8)(c>>16),(Uint8)(c>>8),(Uint8)c,(Uint8)a}; }
static SDL_FPoint pp(Pt p){ return {(float)(GX+p.x*GS),(float)(GY+p.y*GS)}; }
static void geo(const vector<SDL_Vertex>&v,const vector<int>&ix,SDL_Texture*t=0){ SDL_RenderGeometry(ren,t,v.data(),v.size(),ix.data(),ix.size()); }
static void fan(const Poly&p,std::function<SDL_Color(Pt)> col,SDL_Texture*t=0,std::function<Pt(Pt)> uv={}){ vector<SDL_Vertex> v; vector<int> ix; for(auto q:p){ Pt u=uv?uv(q):Pt{0,0}; v.push_back({pp(q),col(q),{u.x,u.y}}); } for(int i=1;i+1<(int)p.size();i++){ ix.push_back(0); ix.push_back(i); ix.push_back(i+1); } geo(v,ix,t); }
static void fill(const Poly&p,u32 c,int a=255){ fan(p,[=](Pt){ return rgba(c,a); }); }
/* trait a bords adoucis : il couvre aussi le bord dentele des cases */
static void seg(Pt a,Pt b,float w,u32 c,int al=255){ SDL_FPoint A=pp(a),B=pp(b); float dx=B.x-A.x,dy=B.y-A.y,l=sqrtf(dx*dx+dy*dy); if(l<.01f) return; dx/=l; dy/=l; float h=std::max(.5f,(float)(w*GS/2)-.5f),f=h+1; vector<SDL_Vertex> v; float o[4]={-f,-h,h,f}; for(int i=0;i<4;i++) for(int e=0;e<2;e++){ SDL_FPoint q=e?B:A; v.push_back({{q.x-dy*o[i],q.y+dx*o[i]},rgba(c,(i==0||i==3)?0:al),{0,0}}); }
  vector<int> ix; for(int i=0;i<3;i++){ int k=i*2; for(int z:{k,k+1,k+2,k+1,k+3,k+2}) ix.push_back(z); } geo(v,ix); }
static void dot(Pt c,float r,u32 col,int al=255){ vector<SDL_Vertex> v; vector<int> ix; SDL_FPoint C=pp(c); float R=std::max(.5f,(float)(r*GS)-.5f); int n=std::clamp((int)(R*1.5f),10,48); v.push_back({C,rgba(col,al),{0,0}}); for(int i=0;i<n;i++){ float a=i*6.2831853f/n; v.push_back({{C.x+cosf(a)*R,C.y+sinf(a)*R},rgba(col,al),{0,0}}); v.push_back({{C.x+cosf(a)*(R+1),C.y+sinf(a)*(R+1)},rgba(col,0),{0,0}}); }
  for(int i=0;i<n;i++){ int a=1+i*2,b=1+(i+1)%n*2; for(int z:{0,a,b,a,a+1,b,a+1,b+1,b}) ix.push_back(z); } geo(v,ix); }
static void outline(const Poly&p,float w,u32 c,int al=255){ int n=p.size(); for(int i=0;i<n;i++) seg(p[i],p[(i+1)%n],w,c,al); if(al==255) for(auto q:p) dot(q,w/2,c); }
static Poly rpoly(float x,float y,float w,float h,float ang=0){ float a=ang*3.14159265f/180,cx=x+w/2,cy=y+h/2; Poly r; for(Pt q:Poly{{-w/2,-h/2},{w/2,-h/2},{w/2,h/2},{-w/2,h/2}}) r.push_back({cx+q.x*cosf(a)-q.y*sinf(a),cy+q.x*sinf(a)+q.y*cosf(a)}); return r; }
static Poly grow(const Poly&p,float k){ Pt c{0,0}; for(auto q:p){ c.x+=q.x/p.size(); c.y+=q.y/p.size(); } Poly r; for(auto q:p) r.push_back({c.x+(q.x-c.x)*k,c.y+(q.y-c.y)*k}); return r; }
static bool inside(const Poly&p,Pt q){ bool in=false; for(size_t i=0,j=p.size()-1;i<p.size();j=i++) if((p[i].y>q.y)!=(p[j].y>q.y)&&q.x<(p[j].x-p[i].x)*(q.y-p[i].y)/(p[j].y-p[i].y)+p[i].x) in=!in; return in; }

/* ---- textes ---- */
struct TS{ int font; float size; u32 top,bot; float w1=0; u32 c1=0; float w2=0; u32 c2=0; float sh=0; };   /* police, taille, degrade, deux contours, relief */
struct TT{ SDL_Texture*t=0; int w=0,h=0; float ox=0,oy=0,adv=0; Uint64 used=0; };
static std::map<string,TT> tcache; static stbtt_fontinfo fnt[2]; static double tcs=0;
static void fonts_init(){ stbtt_InitFont(&fnt[0],POLICE_TITRE,0); stbtt_InitFont(&fnt[1],POLICE_TEXTE,0); }
static vector<int> cps(const string&s){ vector<int> r; for(size_t i=0;i<s.size();){ unsigned char c=s[i++]; int u=c; if(c>=0xC0&&i<s.size()){ int n=c>=0xE0?2:1; u=c&(n==2?15:31); while(n--&&i<s.size()) u=u<<6|(s[i++]&63); } r.push_back(u); } return r; }
static float tw(const string&s,int f,float size){ float k=stbtt_ScaleForPixelHeight(&fnt[f],size),x=0; auto v=cps(s); for(size_t i=0;i<v.size();i++){ int a,l; stbtt_GetCodepointHMetrics(&fnt[f],v[i],&a,&l); x+=a*k; if(i+1<v.size()) x+=stbtt_GetCodepointKernAdvance(&fnt[f],v[i],v[i+1])*k; } return x; }
static vector<u8> swell(const vector<u8>&a,int w,int h,float r){ vector<u8> o=a; if(r<.4f) return o; for(int ring=1;ring<=2;ring++){ float R=r*ring/2; if(ring==1&&r<2) continue; int n=std::clamp((int)(R*5),12,40); for(int i=0;i<n;i++){ float t=i*6.2831853f/n; int dx=(int)lroundf(cosf(t)*R),dy=(int)lroundf(sinf(t)*R); int y0=std::max(0,-dy),y1=std::min(h,h-dy),x0=std::max(0,-dx),x1=std::min(w,w-dx); for(int y=y0;y<y1;y++){ u8*d=&o[(size_t)(y+dy)*w+dx]; const u8*s=&a[(size_t)y*w]; for(int x=x0;x<x1;x++) if(s[x]>d[x]) d[x]=s[x]; } } } return o; }
static TT&bake(const string&s,const TS&z){ char k[160]; snprintf(k,160,"%d|%.1f|%x|%x|%.1f|%x|%.1f|%x|%.1f|",z.font,z.size,z.top,z.bot,z.w1,z.c1,z.w2,z.c2,z.sh); TT&t=tcache[string(k)+s]; t.used=SDL_GetTicks64(); if(t.t) return t;
  float px=(float)(z.size*GS); const stbtt_fontinfo*F=&fnt[z.font]; float sc=stbtt_ScaleForPixelHeight(F,px); int as,de,lg; stbtt_GetFontVMetrics(F,&as,&de,&lg); auto v=cps(s); float m=(float)((z.w1+z.w2+z.sh)*GS)+4; t.adv=tw(s,z.font,z.size); int w=(int)(t.adv*GS+m*2+px*.3f)+2,h=(int)(px*1.15f+m*2)+2; vector<u8> A((size_t)w*h),g; float x=m,base=m+as*sc;
  for(size_t i=0;i<v.size();i++){ int a,l,x0,y0,x1,y1; stbtt_GetCodepointHMetrics(F,v[i],&a,&l); float fx=x-floorf(x); stbtt_GetCodepointBitmapBoxSubpixel(F,v[i],sc,sc,fx,0,&x0,&y0,&x1,&y1); int gw=x1-x0,gh=y1-y0; if(gw>0&&gh>0){ g.assign((size_t)gw*gh,0); stbtt_MakeCodepointBitmapSubpixel(F,g.data(),gw,gh,gw,sc,sc,fx,0,v[i]); for(int j=0;j<gh;j++) for(int q=0;q<gw;q++){ int X=(int)x+x0+q,Y=(int)base+y0+j; if(X>=0&&Y>=0&&X<w&&Y<h){ u8&d=A[(size_t)Y*w+X]; d=std::max(d,g[(size_t)j*gw+q]); } } } x+=a*sc; if(i+1<v.size()) x+=stbtt_GetCodepointKernAdvance(F,v[i],v[i+1])*sc; }
  vector<u8> O1,O2,SHA; if(z.w1>0) O1=swell(A,w,h,z.w1*GS); if(z.w2>0) O2=swell(z.w1>0?O1:A,w,h,z.w2*GS); if(z.sh>0){ const vector<u8>&b=z.w2>0?O2:z.w1>0?O1:A; SHA=b; int n=(int)(z.sh*GS); for(int q=1;q<=n;q++) for(int y=q;y<h;y++) for(int X=q;X<w;X++){ u8 c=b[(size_t)(y-q)*w+X-q]; u8&d=SHA[(size_t)y*w+X]; if(c>d) d=c; } }
  vector<u32> P((size_t)w*h); float y0=m+px*.12f,y1=m+px*.95f; for(int y=0;y<h;y++){ u32 f=lerpc(z.top,z.bot,std::clamp((y-y0)/(y1-y0),0.f,1.f)); for(int X=0;X<w;X++){ size_t i=(size_t)y*w+X; float r=0,gg=0,b=0,a=0; auto over=[&](u32 c,int q){ float e=q/255.f; r=r*(1-e)+(c>>16&255)*e; gg=gg*(1-e)+(c>>8&255)*e; b=b*(1-e)+(c&255)*e; a=a*(1-e)+e; }; if(!SHA.empty()) over(0x0A0818,SHA[i]); if(!O2.empty()) over(z.c2,O2[i]); if(!O1.empty()) over(z.c1,O1[i]); over(f,A[i]); if(a>.002f) P[i]=(u32)(a*255+.5f)<<24|(u32)std::min(255.f,r/a)<<16|(u32)std::min(255.f,gg/a)<<8|(u32)std::min(255.f,b/a); } }
  t.t=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,w,h); if(t.t){ SDL_UpdateTexture(t.t,0,P.data(),w*4); SDL_SetTextureBlendMode(t.t,SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t.t,SDL_ScaleModeLinear); } t.w=w; t.h=h; t.ox=m; t.oy=m; return t; }
/* al : 0 gauche, 1 centre, 2 droite ; (x,y) : point d'ancrage en haut de la ligne ; zoom sans refaire la texture */
static void txt(const string&s,float x,float y,const TS&z,int al=0,float ang=0,float zoom=1){ if(s.empty()) return; TT&t=bake(s,z); if(!t.t) return; float a=t.adv*(al==1?.5f:al==2?1.f:0.f); SDL_FPoint p=pp({x,y}); SDL_FPoint c{(float)(t.ox+a*GS)*zoom,(float)(t.oy+z.size*GS*.5)*zoom}; SDL_FRect d{p.x-c.x,(float)(p.y+z.size*GS*.5)-c.y,t.w*zoom,t.h*zoom}; if(ang==0&&zoom==1){ d.x=roundf(d.x); d.y=roundf(d.y); } SDL_RenderCopyExF(ren,t.t,0,&d,ang,&c,SDL_FLIP_NONE); }
static void txt_gc(bool all){ Uint64 n=SDL_GetTicks64(); for(auto i=tcache.begin();i!=tcache.end();) if(all||n-i->second.used>4000){ if(i->second.t) SDL_DestroyTexture(i->second.t); i=tcache.erase(i); } else ++i; }
static void page_set(int W,int H){ SDL_SetRenderDrawBlendMode(ren,SDL_BLENDMODE_BLEND); double s=std::min(W/1600.,H/900.); GX=(W-1600*s)/2; GY=(H-900*s)/2; GS=s; if(s!=tcs){ txt_gc(true); tcs=s; } }
