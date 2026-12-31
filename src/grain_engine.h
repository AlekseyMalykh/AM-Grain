#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace amgrain {
constexpr unsigned WaveBins=16384, MaxGrains=48;
constexpr float Pi=3.14159265358979323846f;
enum Param : unsigned {Size,Density,Mix,Pitch,Spray,Position,Freeze,Reverse,Width,Feedback,Mode,Sync,Speed,Division,Delay,Contour,Scatter,Quality,
 PitchRandom,Scale,Spread,Filter,Cutoff,Shape,RegionStart,RegionEnd,LfoRate,PosMod,PitchMod,SizeMod,Preset,Morph,Zoom,Flip,LfoOff,Manual,ParamCount};
constexpr std::array<float,ParamCount> Defaults{.36f,.42f,.38f,.5f,.28f,.12f,0.f,0.f,.65f,.15f,0.f,0.f,.625f,.375f,.4f,.5f,0.f,.5f,
 0.f,0.f,.5f,0.f,.65f,0.f,0.f,1.f,.4f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f};
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline float duration(float v){return 12.f*std::pow(20.f,v);} // 12–240 ms
inline float density(float v){return 2.f+30.f*v;}
inline float pitch(float v){return 24.f*v-12.f;}
enum Algorithm : unsigned {Classic,Stretch,Stationary,Cloud,GrainDelay,Stutter};
constexpr const char* Modes[]={"Classic","Stretch","Position","Cloud","Delay","Stutter"};
constexpr const char* Shapes[]={"Random","Mono","Warp","Orbit"};
constexpr const char* Qualities[]={"Eco","Normal","High"};
constexpr const char* Divisions[]={"1/64","1/32","1/16T","1/16","1/8T","1/8","1/4","1/2","1/1"};
constexpr double Beats[]={.0625,.125,1./6,.25,1./3,.5,1.,2.,4.};
inline unsigned choice(float x,unsigned last){return unsigned(unit(x)*last+.5f);}
inline float scanSpeed(float x){return 4.f*x-2.f;}
inline float delayMs(float x){return 25.f*std::pow(152.f,x);}
constexpr const char* Scales[]={"Off","Chrom","Major","Minor","MajPent","MinPent","Fifths"};
constexpr const char* Filters[]={"Off","Lowpass","Hipass"};
constexpr const char* Envelopes[]={"Hann","Tri","Soft","Gate"};
inline float cutoffHz(float v){return 60.f*std::pow(300.f,v);}
inline float lfoHz(float v){return .05f*std::pow(200.f,v);}
inline float tune(float semis,unsigned scale){
 // Intervals are relative to the source. Search within the +/- 1 octave range.
 semis=std::clamp(semis,-12.f,12.f);
 if(!scale)return semis;
 constexpr unsigned masks[]={0,4095,0xab5,0x5ad,0x295,0x4a9,0x081};
 int best=0;
 for(int k=-12;k<=12;++k)
  if((masks[scale]&(1u<<((k+12)%12)))&&std::abs(semis-k)<std::abs(semis-best))best=k;
 return float(best);
}
struct Region {unsigned first,end;};
inline Region region(unsigned valid,double rate,float start,float end){
 unsigned minSize=std::min(valid,unsigned(rate*.020));
 unsigned a=unsigned(std::min(start,end)*valid),b=unsigned(std::max(start,end)*valid);
 a=std::min(a,valid-minSize);
 return {a,std::max(a+minSize,b)};
}
struct Clock { double bpm=0,beat=0; bool playing=false; };
using Params=std::array<float,ParamCount>;
constexpr const char* Presets[]={"Manual","Halo","Drift","Shards","TapeCut","Pocket","Roll","Choir","Double"};
constexpr const char* ZoomNames[]={"Full","Capture","Loop"};
constexpr Params factory(unsigned index){
 Params p=Defaults;
 switch(index){
 case 1: // Ambient, minor pentatonic
  p[Mode]=.6f;p[Size]=.94f;p[Density]=.45f;p[Width]=.95f;p[PitchRandom]=.62f;
  p[Scale]=5.f/6;p[Spray]=.55f;p[Spread]=.65f;p[PosMod]=.55f;p[LfoRate]=.22f;p[Filter]=.5f;p[Cutoff]=.65f;break;
 case 2:
  p[Mode]=.2f;p[Speed]=.43f;p[Size]=1;p[Density]=.68f;p[Spray]=.06f;p[Scatter]=1;
  p[SizeMod]=.35f;p[LfoRate]=.18f;p[PosMod]=.28f;p[Reverse]=.38f;p[Feedback]=.34f;break;
 case 3: // Glitch
  p[Mode]=1;p[Density]=14.f/30;p[Division]=.125f;p[Size]=.35f;p[PitchRandom]=1;p[Scale]=1;
  p[Reverse]=.55f;p[Shape]=1;p[Spray]=.7f;p[Width]=1;p[Filter]=1;p[Cutoff]=.23f;break;
 case 4:
  p[Mode]=.4f;p[Density]=10.f/30;p[Division]=.25f;p[Reverse]=1;p[Size]=.72f;p[Spray]=.08f;
  p[Position]=.45f;p[PosMod]=.78f;p[LfoRate]=.59f;p[Shape]=1;p[Pitch]=.29f;break;
 case 5: // Drums
  p[Mode]=.8f;p[Density]=.2f;p[Division]=.375f;p[Delay]=.625f;p[Spray]=0;p[Size]=.71f;
  p[Feedback]=.43f;p[Width]=.48f;p[Shape]=1;p[Filter]=.5f;p[Cutoff]=.69f;break;
 case 6:
  p[Mode]=1;p[Density]=14.f/30;p[Division]=.125f;p[Size]=.65f;p[Position]=0;p[Spray]=0;
  p[Shape]=1;p[Contour]=.23f;p[Width]=.2f;p[Feedback]=.08f;break;
 case 7: // Vocals
  p[Mode]=.6f;p[Size]=.84f;p[Density]=.48f;p[Spray]=.07f;p[PitchRandom]=.75f;
  p[Scale]=1;p[Width]=.87f;p[Spread]=.65f;p[PosMod]=.09f;p[LfoRate]=.25f;p[Feedback]=.08f;break;
 case 8:
  p[Mode]=.8f;p[Delay]=.105f;p[Size]=.65f;p[Density]=.95f;p[PitchRandom]=.016f;
  p[Width]=.95f;p[Spray]=.15f;p[Feedback]=0;p[Spread]=.7f;p[Shape]=1;break;
 }
 return p;
}
inline Params blendPreset(const Params&manual){
 const unsigned index=choice(manual[Preset],8);
 const float amount=manual[Morph];
 if(!index||amount==0||manual[Manual]>=.5f)return manual;
 Params p=manual;
 const Params target=factory(index);
 for(unsigned i=0;i<Preset;++i){
  switch(i){
   case Mix:case Freeze:case Sync:case Quality:case RegionStart:case RegionEnd:continue;
   case Mode:case Division:case Scatter:case Scale:case Shape:case Filter:
    if(amount>=.5f)p[i]=target[i];
    break;
   default:p[i]=amount==1?target[i]:manual[i]+(target[i]-manual[i])*amount;
  }
 }
 return p;
}
inline Params effective(const Params&manual){
 Params result=blendPreset(manual);
 if(result[Flip]>=.5f)result[Reverse]=1-result[Reverse];
 if(result[LfoOff]>=.5f)result[PosMod]=result[PitchMod]=result[SizeMod]=0;
 return result;
}
// Position is age from the write head. Keep the original default guard for
// long captures, leaving at least 60% of short captures available to Spray.
struct StartRange {
 double guard,span,centre,radius;
 double age(double offset)const{return std::clamp(centre+radius*offset,guard,guard+span);}
};
inline StartRange startRange(double history,double rate,float pos,float spray){
 const double guard=std::min(history*.2,rate*.002*duration(Defaults[Size]));
 const double span=history-2*guard;
 return {guard,span,guard+span*pos,span*spray*.5};
}
struct Visual {
 std::atomic<int> lfo{0},lastPitch{0};
 std::atomic<unsigned> lastSize{0},binFrames{1},sampleRate{44100},partial{0},validFrames{0},pendingPeak{0};
 std::atomic<int> motion[3]{};
 std::atomic<unsigned> centre{0},radius{0},tempo{0},intervalMs{0},triggers{0},locked{0};
 std::array<std::atomic<uint32_t>,WaveBins> wave{};
 std::array<std::atomic<uint32_t>,MaxGrains> grains{};
 std::atomic<uint32_t> waveHead{0}, grainCount{0}, historyMs{0}, status{0}, generation{0};
};
// Retarget from the current value, including when automation changes every block.
struct Ramp {
 float value=0,target=0,delta=0;
 unsigned remaining=0;
 void set(float next,unsigned frames){
  if(!frames){value=target=next;remaining=0;return;}
  if(next==target)return;
  target=next;remaining=frames;delta=(target-value)/frames;
 }
 void tick(){if(remaining){if(--remaining)value+=delta;else value=target;}}
};
inline float cubic(float a,float b,float c,float d,float t){
 // Four-point Catmull-Rom interpolation.
 return b+.5f*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a)));
}
class Engine {
 struct Grain {
  unsigned filter=0,shape=0;
  float coeff=0,lowL=0,lowR=0,spread=1;
  double position=0,step=1,loopEnd=0,loopSpan=0;unsigned age=0,length=0,release=0;bool high=false;float left=1,right=1,pan=.5f,rise=0,fall=0;};
 std::vector<float> left_,right_;
 std::array<float,1025> hann_{};
 std::array<Grain,MaxGrains> grains_{};
 uint64_t written_=0;unsigned valid_=0,mask_=0,history_=0;
 unsigned activeEnd_=0,fadeFrames_=1,releaseFrames_=1,rampFrames_=1;
 Ramp pitch_,position_,feedback_;
 double phase_=0;
 unsigned regionFirst_=0,regionTail_=0;
 double rate_=44100,schedule_=0,scan_=0,anchor_=0,period_=0,expectedBeat_=0;
 double centre_=0,radius_=0;
 unsigned previousMode_=99, repeat_=0,triggers_=0,limit_=24,previousDivision_=99;
 bool locked_=false,synced_=false,wasFrozen_=false;
 float warp_=0,orbit_=0,lastPosition_=0;
 // An asymmetric Hann window with its peak set when the voice starts.
 float envelope(const Grain& g)const{
  // The Hann table is symmetric. The smaller ramp gives the distance
  // from either end to the peak without divisions in the voice loop.
  const float index=std::min(g.age*g.rise,(g.length-g.age)*g.fall);
  const unsigned k=std::min(512u,unsigned(index));
  float env=hann_[k]+(hann_[k+1]-hann_[k])*(index-k);
  if(g.shape==1)env=index/512.f;
  else if(g.shape==2)env*=env;
  else if(g.shape==3)env=std::min(1.f,env*12.f);
  return g.release?env*g.release/releaseFrames_:env;
 }
 uint32_t random_=0x30a95d19u, waveHead_=0, waveSamples_=0, samplesPerBin_=1;
 float waveMin_=0,waveMax_=0,feedbackL_=0,feedbackR_=0,mixSmooth_=0,wetReady_=0;
 bool frozen_=false,startedWet_=false;
 float random(){random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return float(random_>>8)*(1.f/16777216.f);}
 static float clean(float x){return std::isfinite(x)?std::clamp(x,-8.f,8.f):0.f;}
 float read(const std::vector<float>&data,double at,const Grain&g)const{
  const uint64_t index=static_cast<uint64_t>(at);const float fraction=static_cast<float>(at-double(index));
  const float a=data[index&mask_],b=data[(index+1)&mask_];
  if(g.high){
   // Never take cubic neighbours outside this capture, even after thaw.
   double first=g.loopSpan?g.loopEnd-g.loopSpan-fadeFrames_:double(written_-valid_);
   double last=g.loopSpan?g.loopEnd:double(written_-1);
   if(index>first&&index+2<=last)
    return cubic(data[(index-1)&mask_],a,b,data[(index+2)&mask_],fraction);
  }
  return a+(b-a)*fraction;
 }
 static uint16_t encode(float x){return uint16_t(int16_t(std::lround(std::clamp(x,-1.f,1.f)*32767.f)));}
 void updateWave(float l,float r){
  waveMin_=std::min(waveMin_,std::min(l,r));waveMax_=std::max(waveMax_,std::max(l,r));
  if(++waveSamples_<samplesPerBin_)return;
  visual.wave[waveHead_%WaveBins].store(uint32_t(encode(waveMin_))|(uint32_t(encode(waveMax_))<<16),std::memory_order_relaxed);
  visual.waveHead.store(++waveHead_,std::memory_order_release);waveSamples_=0;waveMin_=waveMax_=0;
 }
 void spawn(unsigned frames,double speed,double age,bool backwards,float pan,float peak,const Params&p,Region bounds){
  auto slot=std::find_if(grains_.begin(),grains_.begin()+limit_,[](const Grain&g){return !g.length;});
  if(slot==grains_.begin()+limit_)return;
  const double room=backwards?(valid_-age-4)/(speed+1):(age-4)/speed;
  if(!frozen_&&room<8)return;
  activeEnd_=std::max(activeEnd_,unsigned(slot-grains_.begin())+1);
  slot->shape=choice(p[Shape],3);slot->spread=p[Spread]*2;
  slot->filter=choice(p[Filter],2);slot->lowL=slot->lowR=0;
  if(slot->filter)slot->coeff=1.f-std::exp(-2.f*Pi*std::min(.45f,cutoffHz(p[Cutoff])/float(rate_)));
  slot->high=limit_==MaxGrains;slot->release=0;
  slot->position=double(written_-valid_+bounds.end)-age;slot->step=backwards?-speed:speed;
  // Keep the capture bounds on each voice so thawing cannot move its seam.
  slot->loopEnd=frozen_?double(written_-valid_+bounds.end-1):0.;
  slot->loopSpan=frozen_?double(bounds.end-bounds.first-1-fadeFrames_):0.;
  if(frozen_&&slot->position<slot->loopEnd-slot->loopSpan)slot->position+=slot->loopSpan;
  slot->age=0;slot->length=frozen_?frames:std::min(frames,unsigned(room));slot->pan=unit(pan);
  slot->rise=512.f/(slot->length*peak);
  slot->fall=512.f/(slot->length*(1.f-peak));
  slot->left=std::min(1.0f,std::cos(slot->pan*Pi*.5f)*1.41421356f);
  slot->right=std::min(1.0f,std::sin(slot->pan*Pi*.5f)*1.41421356f);
 }
 void trigger(const Params&p,unsigned mode,unsigned frames,double speed,double beatSamples){
  if(valid_<64)return;
  Region bounds=frozen_?region(valid_,rate_,p[RegionStart],p[RegionEnd]):Region{0,valid_};
  const unsigned history=bounds.end-bounds.first,tail=valid_-bounds.end;
  const double head=double(written_-tail);
  if(bounds.first!=regionFirst_||tail!=regionTail_){
   repeat_=0;regionFirst_=bounds.first;regionTail_=tail;
  }
  auto r=startRange(history,rate_,p[Position],p[Spray]);
  unsigned voices=1;
  switch(mode){
   case Stretch:{
    // The absolute read head moves at Speed, independently of grain pitch.
    if(!repeat_){scan_=r.centre;repeat_=1;}
    else scan_+=(p[Position]-lastPosition_)*r.span;
    lastPosition_=p[Position];
    double offset=std::fmod(scan_-r.guard,r.span);
    if(offset<0)offset+=r.span;
    scan_=r.centre=r.guard+offset;break;
   }
   case Stationary:
    // Pin an absolute point until the position knob moves or the ring overwrites it.
    if(!repeat_||p[Position]!=lastPosition_||head-anchor_>history-r.guard){
     lastPosition_=p[Position];anchor_=head-r.centre;repeat_=1;
    }
    r.centre=head-anchor_;
    r.radius=std::min(r.radius,double(frames)*.5*p[Spray]);break;
   case Cloud:
    voices=std::min(6u,limit_/6);
    r.radius=std::max(r.radius,r.span*.04);break;
   case GrainDelay:{
    const double delay=p[Sync]>=.5f?Beats[choice(p[Delay],8)]*beatSamples:delayMs(p[Delay])*.001*rate_;
    r.guard=8;r.span=history-16;
    r.centre=std::clamp(delay,8.,history-std::min(history*.2,frames*(speed+1)+4));
    r.radius=std::min(delay*.45,r.span*.5)*p[Spray];break;
   }
   case Stutter:{
    // Hold one absolute slice over four launches. Relatch before it expires.
    if(!repeat_||head-anchor_>history-r.guard){
     anchor_=head-r.centre;repeat_=4;
    }
    --repeat_;r.centre=head-anchor_;
    frames=std::min(frames,unsigned(std::max(8.,period_*.98)));
    r.radius=std::min(r.radius,frames*.25*p[Spray]);break;
   }
  }
  centre_=tail+r.centre;radius_=r.radius;++triggers_;
  const unsigned scatter=choice(p[Scatter],3);
  for(unsigned j=0;j<voices;++j){
   float offset=random()*2-1;
   const bool backwards=random()<p[Reverse];
   float pan=(random()-.5f)*p[Width];
   if(scatter==1)pan=0;
   if(scatter==2){
    warp_=std::clamp(warp_*.85f+.35f*offset,-1.f,1.f);
    offset=warp_;pan=warp_*.5f*p[Width];
   }
   if(scatter==3){
    offset=std::sin(orbit_);pan=.5f*p[Width]*std::cos(orbit_);
    orbit_+=Pi*.25f;if(orbit_>=2*Pi)orbit_-=2*Pi;
   }
   const unsigned scale=choice(p[Scale],6);
   const float jitter=p[PitchRandom]>0?(random()*2-1)*12*p[PitchRandom]:0;
   const float note=tune(pitch(p[Pitch])+jitter,scale);
   double ratio=(scale||p[PitchRandom]>0)?std::exp2(note/12.):speed;
   if(!j){visual.lastPitch.store(int(std::lround(100*note)));visual.lastSize.store(unsigned(1000.*frames/rate_+.5));}
   if(mode==Cloud){
    offset=(2.f*j+1.f+offset*.8f)/voices-1.f;
    if(!scale)ratio*=1.+.008*offset;
    pan=offset*.5f*p[Width]*(scatter!=1);
   }
   spawn(frames,ratio,r.age(offset),backwards,.5f+pan,.05f+.9f*p[Contour],p,bounds);
  }
 }
 void clockBlock(Clock clock,const Params&p,unsigned frames,unsigned mode,double beatSamples){
  const unsigned division=choice(p[Division],8);
  const bool sync=p[Sync]>=.5f;
  const bool lock=sync&&clock.playing&&std::isfinite(clock.beat)&&std::abs(clock.beat)<1e10;
  const double period=sync?beatSamples*Beats[division]:rate_/density(p[Density]);
  const bool reset=mode!=previousMode_||locked_!=lock||synced_!=sync||
    (lock&&(division!=previousDivision_||std::abs(clock.beat-expectedBeat_)>2./beatSamples));
  if(reset){
   if(mode!=previousMode_){scan_=0;warp_=orbit_=0;}
   repeat_=0;schedule_=0;
   if(lock){
    const double phase=clock.beat/Beats[division];
    schedule_=std::round((std::ceil(phase-1e-8)-phase)*period);
   }
  }else if(period!=period_){
   // Keep the remaining fraction of this interval. A knob sweep or tempo
   // ramp must not retrigger at audio-block rate or reset the slice/scan.
   schedule_*=period/period_;
  }
  synced_=sync;
  expectedBeat_=clock.beat+frames/beatSamples;
  period_=period;previousMode_=mode;locked_=lock;previousDivision_=division;
  unsigned nextLimit=12u<<choice(p[Quality],2);
  if(nextLimit<limit_){
   for(unsigned i=nextLimit;i<activeEnd_;++i){
    auto &g=grains_[i];
    if(g.length&&!g.release)g.release=releaseFrames_;
   }
  }
  limit_=nextLimit;
  visual.tempo.store(unsigned(rate_*600./beatSamples+.5));
  visual.locked.store(!sync?0:lock?2:1);
  visual.intervalMs.store(unsigned(period*1000./rate_+.5));
 }
 void publish(){
  unsigned alive=0;
  for(unsigned i=0;i<MaxGrains;++i){const auto&g=grains_[i];uint32_t packed=0;
   if(g.length){++alive;const double age=double(written_)-g.position;
    unsigned x=unsigned(std::clamp(age/std::max(1u,history_),0.,1.)*65535.0+.5);
    unsigned y=unsigned(g.pan*127.f);
    unsigned energy=unsigned(envelope(g)*127.f);
    packed=0x80000000u|(g.step<0?0x40000000u:0)|(energy<<23)|(y<<16)|x;
   }visual.grains[i].store(packed,std::memory_order_relaxed);
  }
  visual.centre.store(unsigned(centre_*1000./rate_));visual.radius.store(unsigned(radius_*1000./rate_));
  visual.triggers.store(triggers_);
  visual.pendingPeak.store(uint32_t(encode(waveMin_))|(uint32_t(encode(waveMax_))<<16));
  visual.validFrames.store(valid_);visual.partial.store(waveSamples_);
  visual.grainCount.store(alive,std::memory_order_relaxed);visual.historyMs.store(unsigned(valid_*1000./rate_),std::memory_order_relaxed);
  visual.status.store(frozen_?2u:valid_<rate_*.1?0u:1u,std::memory_order_relaxed);
  visual.generation.fetch_add(1,std::memory_order_release);
 }
public:
 Visual visual;
 void prepare(double rate){
  rate_=std::clamp(rate,8000.,192000.);history_=unsigned(rate_*4);unsigned capacity=1;
  // Protect the oldest sample from the live writer until the longest
  // frozen voice has finished, including after an immediate unfreeze.
  fadeFrames_=unsigned(rate_*.003);
  rampFrames_=unsigned(rate_*.030);releaseFrames_=unsigned(rate_*.005);
  while(capacity<history_+unsigned(std::ceil(rate_*.240))+2)capacity*=2;
  left_.assign(capacity,0);right_.assign(capacity,0);mask_=capacity-1;
  for(unsigned i=0;i<hann_.size();++i)hann_[i]=.5f-.5f*std::cos(2*Pi*float(i)/1024.f);
  phase_=0;regionFirst_=regionTail_=0;
  visual.lastPitch.store(0);visual.lastSize.store(0);visual.lfo.store(0);
  activeEnd_=0;previousMode_=99;repeat_=triggers_=0;centre_=radius_=period_=0;locked_=synced_=wasFrozen_=false;
  random_=0x30a95d19u;visual.locked.store(0);visual.tempo.store(0);visual.intervalMs.store(0);
  grains_={};written_=valid_=waveHead_=waveSamples_=0;waveMin_=waveMax_=0;
  samplesPerBin_=(history_+WaveBins-1)/WaveBins;
  visual.binFrames.store(samplesPerBin_);visual.sampleRate.store(unsigned(rate_));
  for(auto&value:visual.motion)value.store(0);
  schedule_=0;feedbackL_=feedbackR_=0;mixSmooth_=wetReady_=0;frozen_=startedWet_=false;
  for(auto&v:visual.wave)v.store(0);
  visual.waveHead.store(0);publish();
 }
 void process(float**in,float**out,unsigned frames,const Params&p,bool bypass,Clock clock={}){
  if(left_.empty()){for(unsigned i=0;i<frames;++i){out[0][i]=in[0][i];out[1][i]=in[1][i];}return;}
  const double advance=lfoHz(p[LfoRate])/rate_;
  unsigned ramp=previousMode_==99?0:rampFrames_;
  pitch_.set(p[Pitch],ramp);position_.set(p[Position],ramp);feedback_.set(p[Feedback],ramp);
  Params launch=p;
  const double bpm=std::isfinite(clock.bpm)&&clock.bpm>=10&&clock.bpm<=999?clock.bpm:120.;
  const double beatSamples=rate_*60./bpm;
  const unsigned mode=choice(p[Mode],5);
  clockBlock(clock,p,frames,mode,beatSamples);
  const float smooth=1.f-std::exp(-1.f/float(rate_*.012));
  const unsigned minimumFreeze=unsigned(rate_*.1);
  for(unsigned i=0;i<frames;++i){
   pitch_.tick();position_.tick();feedback_.tick();
   const float fb=feedback_.value*.72f;
   const float dryL=clean(in[0][i]),dryR=clean(in[1][i]);
   frozen_=p[Freeze]>=.5f&&(frozen_||valid_>=minimumFreeze);
   if(!frozen_){
    const float l=std::clamp(dryL+feedbackL_*fb,-2.f,2.f),r=std::clamp(dryR+feedbackR_*fb,-2.f,2.f);
    left_[written_&mask_]=l;right_[written_&mask_]=r;++written_;valid_=std::min(history_,valid_+1);updateWave(l,r);
   }
   if(wasFrozen_!=frozen_){if(mode==Stutter)repeat_=0;wasFrozen_=frozen_;}
   if(mode==Stretch&&valid_>=64)scan_+=(frozen_?0.:1.)-scanSpeed(p[Speed]);
   if(schedule_<=0){
    // Only new grains adopt a new pitch/location. Existing voices keep
    // their cursors and finish their own windows across algorithm changes.
    const float mod=float(std::sin(2*Pi*(phase_+advance*i)));
    launch[Position]=unit(position_.value+mod*p[PosMod]*.5f);
    launch[Pitch]=unit(pitch_.value+mod*p[PitchMod]*.5f);
    launch[Size]=unit(p[Size]+mod*p[SizeMod]*.5f);
    visual.motion[0].store(int(launch[Position]*1000));
    visual.motion[1].store(int(launch[Pitch]*1000));
    visual.motion[2].store(int(launch[Size]*1000));
    const unsigned length=std::max(8u,unsigned(duration(launch[Size])*.001*rate_));
    trigger(launch,mode,length,std::exp2(pitch(launch[Pitch])/12.),beatSamples);
    schedule_+=period_;
   }--schedule_;
   float wetL=0,wetR=0,weight=0;unsigned count=0;
   while(activeEnd_&&!grains_[activeEnd_-1].length)--activeEnd_;
   for(unsigned j=0;j<activeEnd_;++j){
    auto&g=grains_[j];if(!g.length)continue;
    if(!g.loopSpan&&(g.position<double(written_-valid_)||g.position>=double(written_)-1)){g.length=0;continue;}
    const float env=envelope(g);
    float l=read(left_,g.position,g),r=read(right_,g.position,g);
    if(g.loopSpan&&g.position>=g.loopEnd-fadeFrames_){
     // The last 3 ms overlap the first 3 ms. Both directions traverse
     // the same blend, with the same interpolation phase on both channels.
     const float blend=float(1.-(g.loopEnd-g.position)/fadeFrames_);
     const double head=g.position-g.loopSpan;
     l+=(read(left_,head,g)-l)*blend;
     r+=(read(right_,head,g)-r)*blend;
    }
    if(g.filter){
     g.lowL+=g.coeff*(l-g.lowL);g.lowR+=g.coeff*(r-g.lowR);
     l=g.filter==1?g.lowL:l-g.lowL;r=g.filter==1?g.lowR:r-g.lowR;
    }
    if(g.spread!=1.f){
     const float mid=.5f*(l+r),side=.5f*(l-r)*g.spread;
     const float gain=1.f/std::max(1.f,g.spread);
     l=(mid+side)*gain;r=(mid-side)*gain;
    }
    wetL+=l*env*g.left;wetR+=r*env*g.right;weight+=env;++count;
    g.position+=g.step;
    if(g.loopSpan){
     if(g.position>=g.loopEnd)g.position-=g.loopSpan;
     else if(g.position<g.loopEnd-g.loopSpan)g.position+=g.loopSpan;
    }
    if(g.release&&--g.release==0)g.length=0;
    if(++g.age>=g.length)g.length=0;
   }
   const float norm=1.f/std::max(1.f,weight);wetL*=norm;wetR*=norm;
   feedbackL_=wetL;feedbackR_=wetR;
   startedWet_|=count!=0;wetReady_+=(float(startedWet_)-wetReady_)*smooth;mixSmooth_+=((bypass?0.f:p[Mix])-mixSmooth_)*smooth;
   const float mix=wetReady_*mixSmooth_;
   out[0][i]=bypass||p[Mix]==0.f?dryL:dryL*(1-mix)+wetL*mix;
   out[1][i]=bypass||p[Mix]==0.f?dryR:dryR*(1-mix)+wetR*mix;
  }
  phase_+=advance*frames;phase_-=std::floor(phase_);
  visual.lfo.store(int(1000*std::sin(2*Pi*phase_)));
  publish();
 }
};
}
