#include "grain_engine.h"
#include <cassert>
#include <cstdio>
using namespace amgrain;
struct Rig {
 Engine e;
 Params p=Defaults;
 float l[256]{},r[256]{},a[256]{},b[256]{};
 float *in[2]={l,r},*out[2]={a,b};
 unsigned time=0;
 Rig(){e.prepare(48000);p[Mix]=1;p[Feedback]=0;p[Spray]=0;p[Position]=.4f;p[Width]=0;run(192000);}
 double run(unsigned frames,double bpm=120,bool playing=true,int block=256){
  double energy=0;
  while(frames){
   unsigned n=std::min(frames,unsigned(block));
   for(unsigned i=0;i<n;++i){l[i]=.6f*std::sin((time+i)*.033f);r[i]=.5f*std::cos((time+i)*.017f);}
   e.process(in,out,n,p,false,{bpm,time*bpm/2880000.,playing});
   for(unsigned i=0;i<n;++i){assert(std::isfinite(a[i])&&std::isfinite(b[i])&&std::abs(a[i])<3&&std::abs(b[i])<3);energy+=std::abs(a[i]);}
   frames-=n;time+=n;
  }
  return energy;
 }
};
static void checkAutomation(){
 for(unsigned block:{48u,120u,240u}){
  Rig r;
  r.p[Mode]=Stretch/5.f;r.p[Freeze]=1;r.p[Speed]=.625f;
  auto &v=r.e.visual;
  unsigned before=v.triggers;
  // Midpoint samples of a linear ramp from 2 to 31 launches/s.
  for(unsigned i=0;i<48000;i+=block){
   r.p[Density]=(i+.5f*block)/48000.f*29.f/30.f;
   r.run(block);
  }
  unsigned count=v.triggers-before;
  std::fprintf(stderr,"Density ramp block %u: %u launches, expected 17\n",block,count);
  assert(count==17&&v.centre<1200&&v.centre>1080);
 }
 Rig s;s.p[Mode]=Stutter/5.f;s.p[Sync]=1;s.p[Division]=3.f/8;
 double beat=0;unsigned first=0,before=s.e.visual.triggers;
 for(unsigned i=0;i<400;++i){
  double bpm=90.+60.*i/400.;
  s.e.process(s.in,s.out,120,s.p,false,{bpm,beat,true});
  beat+=120*bpm/2880000.;
  if(!i)first=s.e.visual.centre;
  if(i==100)assert(s.e.visual.centre>first+100);
 }
 assert(s.e.visual.triggers-before==8);
 puts("PASS density automation across block sizes, continuous Stretch and tempo-ramped Stutter");
}
int main(){
 checkAutomation();
 Rig r;
 auto&p=r.p;auto&v=r.e.visual;
 p[Sync]=1;p[Division]=3.f/8;
 unsigned t=v.triggers;
 assert(r.run(48000,120,true,113)>5&&v.triggers-t==8&&v.intervalMs==125&&v.locked==2);
 t=v.triggers;r.run(48000,90,true,251);assert(v.triggers-t==6);
 r.time=0;t=v.triggers;r.run(1);assert(v.triggers==t+1);
 r.run(100,120,false);assert(v.locked==1);
 p[Mode]=GrainDelay/5.f;p[Delay]=5.f/8;r.time=0;r.run(1);assert(v.centre==250);
 p[Mode]=Stationary/5.f;r.time=0;r.run(1);unsigned c=v.centre;
 r.run(6000);assert(v.centre==c+125);
 p[Mode]=Stutter/5.f;r.time=0;r.run(1);c=v.centre;
 for(unsigned i=1;i<=4;++i){r.run(6000);assert(v.centre==c+125*(i%4));}
 p[Mode]=Stretch/5.f;p[Speed]=.625f;p[Freeze]=1;r.time=0;r.run(1);c=v.centre;
 r.run(12000);assert(v.centre+125==c);
 p[Speed]=.375f;r.run(12000);assert(v.centre==c);
 p[Mode]=Classic/5.f;p[Division]=0;p[Quality]=1;r.run(24000);
 p[Mode]=Cloud/5.f;p[Size]=1;p[Quality]=1;r.time=0;r.run(24000);assert(v.grainCount>24&&v.grainCount<=48);
 for(unsigned mode=0;mode<6;++mode)for(unsigned scatter=0;scatter<4;++scatter){
  p[Mode]=mode/5.f;p[Scatter]=scatter/3.f;p[Contour]=scatter%2;
  p[Spray]=1;p[Width]=1;p[Reverse]=.5f;p[Feedback]=1;p[Freeze]=mode%2;p[Quality]=(scatter%3)/2.f;
  assert(r.run(24000,137,true,149)>1);
  assert(v.grainCount<=(12u<<(scatter%3)));
 }
 puts("PASS sync 90/120 BPM, loop restart, stop, delay, pin, 4x stutter, bidirectional scan, voice caps and all mode/scatter combinations");
}
