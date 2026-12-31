#include "grain_engine.h"
#include <cassert>
#include <cstdio>
using namespace amgrain;
struct Rig {
 Engine e;
 Params p=Defaults;
 float l[240],r[240],a[240],b[240],*in[2]={l,r},*out[2]={a,b};
 Rig(){
  e.prepare(48000);
  p[Mix]=1;p[Feedback]=p[Width]=0;p[Quality]=1;
  p[Density]=1;p[Size]=1;p[Pitch]=1;
  for(unsigned n=0;n<200;++n){
   for(int i=0;i<240;++i){
    l[i]=n>=50&&n<150?.4f:-.8f;
    r[i]=n>=50&&n<150?0.f:.8f;
   }
   tick();
  }
  p[Freeze]=1;p[RegionStart]=.25f;p[RegionEnd]=.75f;
 }
 void tick(){e.process(in,out,240,p,false);}
};
static void isolation(){
 for(unsigned mode=0;mode<6;++mode)for(unsigned rev=0;rev<2;++rev){
  Rig s;s.p[Mode]=mode/5.f;s.p[Reverse]=float(rev);s.p[Spray]=1;
  if(rev)std::swap(s.p[RegionStart],s.p[RegionEnd]);
  s.p[PitchRandom]=1;s.p[Scale]=.5f;s.p[PosMod]=s.p[PitchMod]=s.p[SizeMod]=1;
  double energy=0;
  for(unsigned n=0;n<150;++n){
   if(n==85)s.p[RegionEnd]=s.p[RegionStart]=.5f;
   s.tick();
   if(n<55)continue;
   for(unsigned i=0;i<240;++i){
    assert(std::abs(s.b[i])<.0001f&&std::isfinite(s.a[i]));
    energy+=std::abs(s.a[i]);
   }
  }
  assert(energy>1);
 }
 puts("PASS isolated Freeze audio in six modes, reverse, crossed and coincident markers");
}
static double level(float filter,float spread,float shape,bool right=false){
 Rig s;s.p[Filter]=filter;s.p[Cutoff]=.4f;s.p[Spread]=spread;s.p[Shape]=shape;
 s.p[Density]=.13f;
 double sum=0;
 for(unsigned n=0;n<185;++n){
  s.tick();
  if(n>70)for(unsigned i=0;i<240;++i)sum+=std::abs(right?s.b[i]:s.a[i]);
 }
 return sum;
}
int main(){
 static_assert(ParamCount==36&&Quality==17&&PitchRandom==18);
 for(int i=-120;i<=120;++i){
  float n=tune(i*.1f,5);
  assert(n>=-12&&n<=12&&n==std::round(n));
  assert(0x4a9&(1<<((int(n)+12)%12)));
 }
 assert(tune(4.1f,2)==4&&tune(3.1f,3)==3&&tune(6.f,6)==7&&tune(1.2f,0)==1.2f);
 auto small=region(4800,48000,1,1);assert(small.first==3840&&small.end==4800);
 isolation();
 double raw=level(0,.5f,0);
 assert(level(1,.5f,0)<raw*.02&&level(.5f,.5f,0)>raw*.95);
 assert(level(0,.5f,2.f/3)<raw*.9&&level(0,.5f,1)>raw*1.35);
 assert(level(0,0,0,true)>raw*.48&&level(0,1,0,true)>raw*.24);
 Rig s;s.p[Pitch]=s.p[Position]=s.p[Size]=.5f;
 s.p[PosMod]=s.p[SizeMod]=s.p[PitchMod]=1;s.p[LfoRate]=.65f;
 int low=1300,high=-1300;unsigned smallSize=300,bigSize=0,lo=1000,hi=0;
 for(int i=0;i<240;++i){
  s.tick();if(i<15)continue;
  auto &v=s.e.visual;
  low=std::min(low,v.lastPitch.load());high=std::max(high,v.lastPitch.load());
  smallSize=std::min(smallSize,v.lastSize.load());bigSize=std::max(bigSize,v.lastSize.load());
  lo=std::min(lo,v.centre.load());hi=std::max(hi,v.centre.load());
 }
 assert(low<-1100&&high>1100&&smallSize<16&&bigSize>215&&hi-lo>260);
 puts("PASS pitch intervals, stereo spread, filter response, envelope shapes and three LFO destinations");
}
