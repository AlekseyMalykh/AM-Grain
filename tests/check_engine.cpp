#include "grain_screen.h"
#include <cassert>
#include <iostream>
static void checkRange(){
 using namespace amgrain;
 Visual v;v.status.store(2);
 std::vector<uint32_t> pixels(320*218);
 sample_screen_frame_t f{};f.width=f.stride=320;f.height=218;f.pixels=pixels.data();
 auto range=[&](const std::array<float,ParamCount>&p){
  drawScreen(f,v,p);
  return std::vector<uint32_t>(pixels.begin()+65*320,pixels.begin()+66*320);
 };
 for(unsigned ms:{100u,750u,4000u}){
  v.historyMs.store(ms);
  auto p=Defaults;p[Position]=.75f;p[Spray]=.3f;
  auto initial=range(p);
  assert(std::count(initial.begin(),initial.end(),0xffc247u)>0);
  for(unsigned i=0;i<ParamCount;++i)if(i!=Position&&i!=Spray&&i!=RegionStart&&i!=RegionEnd&&i!=Zoom){
   for(float value:{0.f,1.f}){auto q=p;q[i]=value;assert(range(q)==initial);}
  }
  auto cropped=p;cropped[RegionStart]=.35f;cropped[RegionEnd]=.7f;assert(range(cropped)!=initial);
  p[Position]=.1f;assert(range(p)!=initial);
  auto moved=range(p);p[Spray]=1.f;assert(range(p)!=moved);
 }
 std::cout<<"PASS screen range stable at 100, 750 and 4000 ms; Position and Spray respond\n";
}
static void checkFrozenLoop(unsigned rate,bool reverse,bool full,bool thaw){
 using namespace amgrain;
 Engine e;e.prepare(rate);
 auto p=Defaults;p[Mix]=1;p[Feedback]=p[Spray]=p[Width]=0;
 p[Size]=1;p[Pitch]=full?.8125f:1.f;p[Density]=0;p[Reverse]=reverse?1:0;
 p[Position]=reverse?1:0;
 const unsigned capture=full?rate*5:rate/10;
 // A ramp with mismatched endpoints exposes hard wraps. The right
 // channel is constant to reveal missing frames and overwritten history.
 std::vector<float> l(capture),r(capture,.5f),a(capture),b(capture);
 for(unsigned i=0;i<capture;++i)l[i]=float(i)/capture-.5f;
 float *in[]={l.data(),r.data()},*out[]={a.data(),b.data()};
 e.process(in,out,capture,p,false);
 p[Freeze]=1;p[Mode]=Stationary/5.f;
 const unsigned block=rate/100;
 l.assign(capture,0);r.assign(capture,0);
 in[0]=l.data();in[1]=r.data();
 float previous=0,delta=0,mid=0;
 for(unsigned k=0;k<26;++k){
  if(k==2&&thaw)p[Freeze]=0;
  e.process(in,out,block,p,false);
  for(unsigned i=0;i<block;++i){
   assert(std::isfinite(a[i])&&std::isfinite(b[i]));
   delta=std::max(delta,std::abs(a[i]-previous));previous=a[i];
  }
  if(k==12)mid=b[0];
 }
 std::cerr<<"Freeze "<<rate<<" reverse="<<reverse<<" full="<<full<<" thaw="<<thaw<<" mid="<<mid<<" max jump="<<delta<<"\n";
 assert(mid>.48f&&mid<.51f&&delta<.10f);
 assert(e.visual.grainCount==0&&e.visual.status==(thaw?1u:2u));
}
static void checkFactoryAndZoom(){
 using namespace amgrain;
 Params m=Defaults;m[Mix]=.87f;m[Freeze]=1;m[Quality]=1;m[RegionStart]=.4f;m[RegionEnd]=.6f;
 for(unsigned i=1;i<=8;++i){
  m[Preset]=i/8.f;
  auto p=effective(m);
  for(unsigned k:{Mix,Freeze,Sync,Quality,RegionStart,RegionEnd})assert(p[k]==m[k]);
  for(float x:p)assert(x>=0&&x<=1);
  m[Manual]=1;assert(effective(m)==m);m[Manual]=0;
  m[Morph]=0;assert(effective(m)==m);m[Morph]=1;
  m[Flip]=m[LfoOff]=1;auto q=effective(m);
  assert(q[Reverse]==1-p[Reverse]&&!q[PitchMod]&&!q[SizeMod]&&!q[PosMod]);
  m[Flip]=m[LfoOff]=0;
 }
 Engine e,z;e.prepare(48000);z.prepare(48000);
 std::vector<float> l(4800),r(4800),a(4800),b(4800),c(4800),d(4800);
 float *in[]={l.data(),r.data()},*out[]={a.data(),b.data()},*other[]={c.data(),d.data()};
 l[2160]=1;r[2640]=-1; // 45 ms and 55 ms inside a 40-60 ms loop
 m[Preset]=0;m[Density]=0;m[Feedback]=0;
 e.process(in,out,4800,m,false);z.process(in,other,4800,m,false);
 m[Zoom]=1;e.process(in,out,1,m,false);m[Zoom]=0;z.process(in,other,1,m,false);
 std::vector<uint32_t> pixels(320*218);
 sample_screen_frame_t f{};f.width=f.stride=320;f.height=218;f.pixels=pixels.data();
 m[Zoom]=1;drawScreen(f,e.visual,m);
 auto hasPeak=[&](int x,int y){
  for(int dx=-6;dx<=6;++dx)if(pixels[320*y+x+dx]==0x69bfdf)return true;
  return false;
 };
 assert(hasPeak(86,78)&&hasPeak(235,116));
 m[Zoom]=0;drawScreen(f,e.visual,m);
 assert(!hasPeak(86,78)&&!hasPeak(235,116));
 m[Density]=1;
 for(int i=0;i<8;++i){
  m[Zoom]=1;e.process(in,out,4800,m,false);
  m[Zoom]=0;z.process(in,other,4800,m,false);
  assert(a==c&&b==d);
 }
 std::cout<<"PASS 8 preset recalls, switches, 20 ms zoom peak alignment and identical zoom audio\n";
}
int main(){
 checkFactoryAndZoom();
 for(unsigned rate:{8000u,44100u,48000u,96000u})for(bool reverse:{false,true}){
  checkFrozenLoop(rate,reverse,false,false);
  checkFrozenLoop(rate,reverse,true,true);
 }
 checkRange();
 using namespace amgrain;Engine e;auto p=Defaults;p[Mix]=1;std::array<float,256> l{},r{},ol{},orr{};float*in[]={l.data(),r.data()};float*out[]={ol.data(),orr.data()};
 for(double rate:{44100.,48000.,96000.}){
  e.prepare(rate);p=Defaults;p[Mix]=1;
  for(unsigned n=0;n<40;++n){for(unsigned i=0;i<256;++i){l[i]=.25f*std::sin((n*256+i)*.04f);r[i]=.23f*std::sin((n*256+i)*.057f);}e.process(in,out,256,p,false);}
  p[Freeze]=1;e.process(in,out,256,p,false);assert(e.visual.status.load()==2);unsigned head=e.visual.waveHead.load(),len=e.visual.historyMs.load();
  p[Size]=1;p[Pitch]=1;p[Reverse]=1;p[Density]=1;l.fill(0);r.fill(0);
  float energy=0;for(unsigned n=0;n<100;++n){e.process(in,out,256,p,false);for(float x:ol){assert(std::isfinite(x));energy+=std::abs(x);}}
  assert(e.visual.waveHead.load()==head&&e.visual.historyMs.load()==len&&e.visual.status.load()==2&&energy>1);
  p[Freeze]=0;e.process(in,out,256,p,false);assert(e.visual.status.load()==1);
 }
 std::cout<<"PASS short Freeze capture stays frozen through parameter extremes at 44.1/48/96 kHz; actual read-only waveform, sustained granular output, unfreeze resumes writing\n";
}
