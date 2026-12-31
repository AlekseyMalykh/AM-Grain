#pragma once
#include "grain_engine.h"
#include "sample_screen.h"
#include <cstdio>
#include <cstring>

namespace amgrain {
// Compact 5 x 7 glyphs; all graphics are drawn directly into the host's framebuffer.
inline const uint8_t* glyph(char c){
 static constexpr uint8_t alphabet[26][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
 static constexpr uint8_t digits[10][7]={
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},
 {31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
 static constexpr uint8_t space[7]={0},dot[7]={0,0,0,0,0,0,4},minus[7]={0,0,0,31,0,0,0},plus[7]={0,4,4,31,4,4,0},slash[7]={1,1,2,4,8,16,16},percent[7]={17,2,4,8,16,17,0};
 if(c>='a'&&c<='z')c=char(c-'a'+'A');
 if(c>='A'&&c<='Z')return alphabet[c-'A'];
 if(c>='0'&&c<='9')return digits[c-'0'];
 switch(c){case '.':return dot;case '-':return minus;case '+':return plus;case '/':return slash;case '%':return percent;default:return space;}
}
struct Canvas {
 const sample_screen_frame_t& f;
 int sx(int x)const{return int(int64_t(x)*f.width/320);}
 int sy(int y)const{return int(int64_t(y)*f.height/218);}
 void pixel(int x,int y,uint32_t c){if(x>=0&&y>=0&&x<int(f.width)&&y<int(f.height))f.pixels[unsigned(y)*f.stride+unsigned(x)]=c;}
 void rect(int x,int y,int w,int h,uint32_t c){
  int x0=std::max(0,sx(x)),x1=std::min(int(f.width),sx(x+w)),y0=std::max(0,sy(y)),y1=std::min(int(f.height),sy(y+h));
  if(x0>=x1||y0>=y1)return;
  for(int row=y0;row<y1;++row)std::fill(f.pixels+row*f.stride+x0,f.pixels+row*f.stride+x1,c);
 }
 void line(int x0,int y0,int x1,int y1,uint32_t c){
  x0=sx(x0);x1=sx(x1);y0=sy(y0);y1=sy(y1);int dx=std::abs(x1-x0),dy=-std::abs(y1-y0),mx=x0<x1?1:-1,my=y0<y1?1:-1,err=dx+dy;
  for(;;){pixel(x0,y0,c);if(x0==x1&&y0==y1)break;int e=2*err;if(e>=dy){err+=dy;x0+=mx;}if(e<=dx){err+=dx;y0+=my;}}
 }
 void text(int x,int y,const char*s,uint32_t c,int scale=1){for(;*s;++s,x+=6*scale){auto*g=glyph(*s);for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(g[row]&(16>>col))rect(x+col*scale,y+row*scale,scale,scale,c);}}
 void disk(int x,int y,int r,uint32_t c){for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx)if(dx*dx+dy*dy<=r*r)rect(x+dx,y+dy,1,1,c);}
};
inline uint32_t blend(uint32_t a,uint32_t b,unsigned alpha){alpha=std::min(alpha,255u);unsigned inv=255-alpha;return (((((a>>16)&255)*inv+((b>>16)&255)*alpha)/255)<<16)|(((((a>>8)&255)*inv+((b>>8)&255)*alpha)/255)<<8)|(((a&255)*inv+(b&255)*alpha)/255);}
inline void drawScreen(const sample_screen_frame_t&f,const Visual&v,const std::array<float,ParamCount>&p){
 constexpr uint32_t bg=0x000000,panel=0x11171d,grid=0x36424d,hint=0x9ba5b0;
 constexpr uint32_t white=0xffffff,amber=0xffc247,blue=0x69bfdf,green=0x32c780;
 Canvas c{f};c.rect(0,0,320,218,bg);
 const unsigned mode=choice(p[Mode],5),ms=v.historyMs.load(),active=v.grainCount.load();
 const unsigned sync=v.locked.load(),interval=v.intervalMs.load();
 const bool frozen=v.status.load()==2;
 const unsigned cap=12u<<choice(p[Quality],2);
 char info[48];
 // Am MOD paints its own header at 0..15 and knob bank at 191..217.
 c.rect(6,16,308,34,panel);c.rect(6,16,2,34,amber);
 const unsigned preset=choice(p[Preset],8);
 if(preset&&p[Manual]<.5f)std::snprintf(info,sizeof info,"%s %.0f%%",Presets[preset],p[Morph]*100);
 else std::snprintf(info,sizeof info,"MANUAL  %02u/06",mode+1);
 c.text(13,20,info,amber);
 c.text(13,32,mode==GrainDelay?"GRAIN DELAY":Modes[mode],white,2);
 std::snprintf(info,sizeof info,"%02u/%02u GRAINS",active,cap);c.text(107,20,info,hint);
 c.text(193,20,frozen?"FREEZE":p[Freeze]>=.5f?"WAIT":"LIVE",frozen?amber:green);
 if(sync)std::snprintf(info,sizeof info,"%u BPM",(v.tempo.load()+5)/10);
 else std::snprintf(info,sizeof info,"%.1f/S",density(p[Density]));
 c.text(252,20,info,white);
 if(sync)std::snprintf(info,sizeof info,"%s %s",sync==2?"SYNC":"BPM",Divisions[choice(p[Division],8)]);
 else std::snprintf(info,sizeof info,"FREE %u MS",interval);
 c.text(228,37,info,amber);
 c.rect(6,52,308,83,panel);
 const auto bounds=frozen?region(ms,1000,p[RegionStart],p[RegionEnd]):Region{0,ms};
 const unsigned tail=ms-bounds.end,window=bounds.end-bounds.first;
 const bool cropped=window!=ms;
 const unsigned zoom=frozen?choice(p[Zoom],2):0;
 const double newest=zoom==2?tail:0;
 const double span=std::max(1u,zoom==2?window:zoom?ms:4000u);
 auto xOf=[&](double age){return 309-int(std::clamp((age-newest)/span,0.,1.)*298+.5);};
 const bool modulated=p[PosMod]>0||p[PitchMod]>0||p[SizeMod]>0;
 double centre=v.centre.load(),radius=v.radius.load();
 if((mode==Classic&&!p[PosMod])||!v.triggers.load()){
  auto r=startRange(window,1000,p[Position],p[Spray]);centre=tail+r.centre;radius=r.radius;
 }
 if(ms){
  centre=std::clamp(centre,double(tail),double(tail+window));
  int a=xOf(std::min(double(tail+window),centre+radius)),b=xOf(std::max(double(tail),centre-radius));
  c.rect(a,65,std::max(1,b-a+1),63,0x362b18);
  c.rect(a,65,std::max(1,b-a+1),2,amber);
 }
 const unsigned gridMs=sync?interval:500;
 if(gridMs)for(unsigned t=gridMs;t<4000;t+=gridMs){
  if(t<=newest||t>=newest+span||(gridMs<span/44&&t/gridMs%4))continue;
  const int x=xOf(t);c.line(x,68,x,126,0x283440);
 }
 c.line(11,97,309,97,grid);
 // Aggregate stereo peaks per LCD column at the current time scale.
 // The newest completed bin ends just before the partial one.
 const unsigned head=v.waveHead.load(std::memory_order_acquire);
 const unsigned bin=v.binFrames.load(),partial=v.partial.load(),valid=v.validFrames.load();
 const double samplesPerMs=v.sampleRate.load()*.001;
 for(int x=11;x<=309;++x){
  const double age=newest+(309-x)*span/299;
  const double from=age*samplesPerMs;
  if(from>=valid)continue;
  const double until=std::min(double(valid),from+span*samplesPerMs/299);
  unsigned first=unsigned(std::max(0.,from-partial)/bin);
  unsigned last=std::min(WaveBins,unsigned(std::ceil(std::max(0.,until-partial)/bin)));
  int lo=0,hi=0;
  auto peak=[&](uint32_t pair){
   lo=std::min(lo,int(int16_t(pair&65535)));hi=std::max(hi,int(int16_t(pair>>16)));
  };
  if(from<partial)peak(v.pendingPeak.load());
  for(unsigned k=first;k<last;++k)peak(v.wave[(head-1-k)%WaveBins].load(std::memory_order_relaxed));
  bool dim=cropped&&(age<tail||age>tail+window);
  c.line(x,97-hi*26/32767,x,97-lo*26/32767,dim?grid:blue);
 }
 if(ms){
  const int x=xOf(centre);c.line(x,67,x,129,white);
  c.rect(x-2,67,5,3,white);c.rect(x-1,70,3,2,white);
 }
 for(const auto&slot:v.grains){
  const uint32_t g=slot.load(std::memory_order_relaxed);if(!(g&0x80000000u))continue;
  const double age=(g&65535)*4000./65535;
  if(age<newest||age>newest+span)continue;
  const int x=xOf(age),amp=((g>>23)&127)*2;
  const auto tint=g&0x40000000u?0x39c1d6u:amber;
  const int y=71+int(((g>>16)&127)*51/127);
  c.line(x,71,x,124,blend(panel,tint,72+amp/2));c.disk(x,y,1+amp/120,tint);
 }
 if(cropped){
  int a=xOf(tail+window),b=xOf(tail);
  c.rect(a,68,1,62,green);c.rect(b,68,1,62,green);
  c.rect(a,129,b-a+1,2,green);
 }
 if(frozen&&ms){
  c.rect(11,132,299,2,grid);
  int left=11+int(299.*bounds.first/ms);
  c.rect(left,132,std::max(1,int(299.*window/ms)),2,green);
 }
 std::snprintf(info,sizeof info,zoom==2?"LOOP %.2f S":zoom?"CAP %.2f S":"BUF %.2f S",zoom==2?window*.001:ms*.001);c.text(11,55,info,hint);
 std::snprintf(info,sizeof info,"HEAD %.2f S",centre*.001);c.text(116,55,info,white);
 std::snprintf(info,sizeof info,"%+.1f ST",v.triggers.load()?v.lastPitch.load()*.01:pitch(p[Pitch]));c.text(254,55,info,hint);
 // Direction is a property of the scan, distinct from grain reversal.
 if(mode==Stretch){
  const float speed=scanSpeed(p[Speed]);
  const int sign=speed<0?-1:1;
  int x=182,tip=x+int(std::abs(speed)*18)*sign;
  if(std::abs(speed)<.01f){c.rect(x,35,3,9,amber);c.rect(x+6,35,3,9,amber);}
  else{
   if(std::abs(tip-x)<8)tip=x+8*sign;
   c.rect(std::min(x,tip),39,std::abs(tip-x)+1,2,amber);
   c.line(tip,39,tip-5*sign,34,amber);c.line(tip,40,tip-5*sign,45,amber);
  }
  std::snprintf(info,sizeof info,"%+.2fX",speed);c.text(103,37,info,white);
 }
 for(int k=0;k<3;++k)c.rect(6+k*104,137,100,36,panel);
 if(modulated){
  constexpr unsigned base[]={Position,Pitch,Size},depth[]={PosMod,PitchMod,SizeMod};
  constexpr const char* names[]={"POS","PITCH","SIZE"};
  for(int i=0;i<3;++i){
   const int x=11+i*104;
   float m=v.triggers.load()?v.motion[i].load()*.001f:p[base[i]];
   c.text(x,141,names[i],hint);
   if(i==0)std::snprintf(info,sizeof info,"%.0f%%",m*100);
   if(i==1)std::snprintf(info,sizeof info,"%+.1f ST",pitch(m));
   if(i==2)std::snprintf(info,sizeof info,"%.0f MS",duration(m));
   c.text(x+43,141,info,white);
   auto at=[&](float value){return x+int(89*unit(value));};
   int lo=at(p[base[i]]-.5f*p[depth[i]]),hi=at(p[base[i]]+.5f*p[depth[i]]);
   c.rect(x,160,90,3,grid);c.rect(lo,160,hi-lo+1,3,blue);
   c.rect(at(p[base[i]]),155,1,13,white);c.disk(at(m),161,3,amber);
  }
 }else{
 const unsigned shape=choice(p[Shape],3);
 c.text(11,141,Envelopes[shape],hint);
 float peak=.05f+.9f*p[Contour];
 int prev=169;
 for(int i=1;i<=88;++i){
  float t=i/88.f;float phase=t<peak?t*.5f/peak:1.f-(1.f-t)*.5f/(1.f-peak);
  float env=.5f*(1-std::cos(2*Pi*phase));
  if(shape==1)env=2*std::min(phase,1-phase);
  if(shape==2)env*=env;
  if(shape==3)env=std::min(1.f,env*12);
  int y=169-int(16*env);c.line(10+i,prev,11+i,y,amber);prev=y;
 }
 unsigned scale=choice(p[Scale],6);
 c.text(115,141,scale?"SCALE":"SPRAY",hint);
 c.text(115,153,scale?Scales[scale]:Shapes[choice(p[Scatter],3)],white,2);
 constexpr const char* labels[]={"SIZE","SPEED","POSITION","VOICES","DELAY","REPEAT"};
 c.text(219,141,labels[mode],hint);
 switch(mode){
  case Stretch:std::snprintf(info,sizeof info,"%+.2fX",scanSpeed(p[Speed]));break;
  case Stationary:std::snprintf(info,sizeof info,"%.0f%%",p[Position]*100);break;
  case Cloud:std::snprintf(info,sizeof info,"%u/HIT",std::min(6u,cap/6));break;
  case GrainDelay:if(sync)std::snprintf(info,sizeof info,"%s",Divisions[choice(p[Delay],8)]);
    else std::snprintf(info,sizeof info,"%.0f MS",delayMs(p[Delay]));
    break;
  case Stutter:std::snprintf(info,sizeof info,"4X");break;
  default:std::snprintf(info,sizeof info,"%.0f MS",v.lastSize.load()?double(v.lastSize.load()):duration(p[Size]));
 }
 c.text(219,153,info,white,2);
 }
 c.text(12,178,f.shift?"SHIFT":"MAIN",amber);
 if(modulated){
  std::snprintf(info,sizeof info,"LFO %.2f HZ",lfoHz(p[LfoRate]));c.text(55,178,info,white);
  c.rect(136,181,54,1,grid);c.disk(163+v.lfo.load()*25/1000,181,2,amber);
 }else if(p[LfoOff]<.5f)c.text(76,178,"DATA / BANK",hint);
 unsigned filter=choice(p[Filter],2);
 if(filter)std::snprintf(info,sizeof info,"%s %.0f HZ",filter==1?"LP":"HP",cutoffHz(p[Cutoff]));
 else std::snprintf(info,sizeof info,"LOOP / BUTTONS");
 if(p[LfoOff]>=.5f)c.text(75,178,"LFO OFF",amber);
 if(p[Flip]>=.5f)std::snprintf(info,sizeof info,"FLIP  REV %.0f%%",p[Reverse]*100);
 c.text(213,178,info,p[Flip]>=.5f?amber:hint);
}
}
