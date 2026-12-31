#include "grain_engine.h"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace amgrain;
static void checkRamps(){
 Ramp r;
 r.set(.2f,0);r.set(.8f,1440);
 for(int i=0;i<720;++i)r.tick();
 assert(std::abs(r.value-.5f)<.0001f);
 r.set(.1f,1440);
 for(int i=0;i<1440;++i){
  float prev=r.value;r.tick();assert(r.value<=prev&&prev-r.value<.001f);
 }
 assert(r.value==.1f&&r.remaining==0);
 double lin=0,cub=0;
 auto sample=[](float x){return std::sin(.81f*x);};
 for(int i=0;i<1000;++i){
  float t=float(i%31)/31,a=sample(i-1),b=sample(i),c=sample(i+1),d=sample(i+2),ref=sample(i+t);
  lin+=std::pow(b+(c-b)*t-ref,2);
  cub+=std::pow(cubic(a,b,c,d,t)-ref,2);
 }
 assert(cub<lin*.1);
 std::printf("PASS ramps and fractional sine RMS error: linear %.6f cubic %.6f\n",std::sqrt(lin/1000),std::sqrt(cub/1000));
}
struct Fixture{
 static constexpr unsigned rate=48000;
 Engine e;Params p=Defaults;
 float l[256],r[256],a[256],b[256],*in[2]={l,r},*out[2]={a,b};
 unsigned time=0;
 Fixture(){
  e.prepare(rate);p[Mode]=Cloud/5.f;p[Quality]=1;p[Mix]=1;p[Size]=1;p[Width]=0;
  p[Position]=.5f;p[Feedback]=0;p[Sync]=1;p[Division]=0;p[Spray]=0;
  for(unsigned i=0;i<256;++i){l[i]=.4f;r[i]=-.3f;}
  for(int i=0;i<200;++i)process(256);
  p[Freeze]=1;
  for(int i=0;i<100;++i)process(256);
  assert(e.visual.grainCount==48);
 }
 void process(unsigned n){
  e.process(in,out,n,p,false,{125,time/23040.,true});time+=n;
 }
};
static void transition(){
 Fixture f;auto&p=f.p;
 float prev=f.a[255],maxJump=0;
 p[Quality]=0;
 for(unsigned i=0;i<240;++i){
  f.process(1);
  if(!i)assert(f.e.visual.grainCount>12);
  maxJump=std::max(maxJump,std::abs(f.a[0]-prev));prev=f.a[0];
 }
 assert(f.e.visual.grainCount<=12);
 // Transitions under a steady stereo signal, including simultaneous
 // parameter changes. These expose hard cuts even with no input transients.
 for(int i=0;i<72;++i){
  p[Mode]=(i%6)/5.f;p[Quality]=((i/2)%3)/2.f;
  p[Pitch]=i%2;p[Position]=1-p[Pitch];p[Feedback]=p[Pitch];
  f.process(256);
  for(unsigned j=0;j<256;++j){
   assert(std::isfinite(f.a[j])&&std::isfinite(f.b[j]));
   maxJump=std::max(maxJump,std::abs(f.a[j]-prev));prev=f.a[j];
  }
 }
 std::printf("Max adjacent change on constant source %.6f\n",maxJump);
 assert(maxJump<.04f);
}
static void checkPosition(){
 Fixture f;
 f.p[Mode]=Classic;f.p[Position]=1;f.p[Sync]=0;f.p[Density]=1;
 f.process(1);
 unsigned start=f.e.visual.centre;
 assert(start>520&&start<550);
 for(int i=0;i<6;++i)f.process(256);
 assert(f.e.visual.centre>900);
 // Retarget just before an onset. A hard jump would land near 100 ms.
 for(int i=0;i<5;++i)f.process(256);
 f.p[Position]=0;f.process(256);
 assert(f.e.visual.centre>700&&f.e.visual.centre<900);
 puts("PASS smoothed position at staggered grain onsets");
}
static void benchmark(){
 Fixture f;
 constexpr int blocks=1875;
 auto start=std::chrono::steady_clock::now();
 unsigned peak=0;double sum=0;
 for(int i=0;i<blocks;++i){
  f.process(256);
  unsigned n=f.e.visual.grainCount;peak=std::max(peak,n);sum+=n;
 }
 double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 assert(peak==48&&sum/blocks>40);
 std::printf("Cloud 48 kHz, 256 frames, %.2f mean / %u peak voices: 10 s audio in %.4f s (%.2f%% of real time on test machine)\n",sum/blocks,peak,wall,10*wall);
}
int main(){checkRamps();checkPosition();transition();benchmark();}
