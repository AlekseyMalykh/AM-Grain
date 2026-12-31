#include "grain_screen.h"
#include "mpc_vst2_abi.h"
#include <memory>
#include <new>

namespace amgrain {
struct Plugin {
 AEffect effect{};
 audioMasterCallback host=nullptr;
 Engine engine;
 std::array<std::atomic<float>,ParamCount> params{};
 std::atomic<bool> bypass{false};
 double rate=44100;
 unsigned redrawSamples=0;
 bool prepared=false,screenHost=false;
 explicit Plugin(audioMasterCallback h):host(h){for(unsigned i=0;i<ParamCount;++i)params[i].store(Defaults[i]);}
 std::array<float,ParamCount> values()const{std::array<float,ParamCount> result{};for(unsigned i=0;i<ParamCount;++i)result[i]=params[i].load(std::memory_order_relaxed);return result;}
 void redraw(){if(screenHost&&host)host(&effect,audioMasterVendorSpecific,SAMPLE_SCREEN_VST2,0,nullptr,0.f);}
};
static Plugin* self(const AEffect* e){return static_cast<Plugin*>(e->object);}
static bool isButton(int i){return i==Freeze||i==Sync||i==Flip||i==LfoOff||i==Manual;}
static void set(AEffect* e,VstInt32 index,float value){if(index<0||index>=int(ParamCount))return;auto*p=self(e);value=unit(value);if(isButton(index))value=value>=.5f?1.f:0.f;p->params[index].store(value,std::memory_order_relaxed);}
static float get(AEffect* e,VstInt32 index){return index>=0&&index<int(ParamCount)?self(e)->params[index].load(std::memory_order_relaxed):0.f;}
static void str(void*out,const char*s,unsigned length){if(!out)return;const auto n=std::min<size_t>(length,std::strlen(s));std::memcpy(out,s,n);static_cast<char*>(out)[n]=0;}
static bool screenDraw(const void* plugin,const sample_screen_frame_t* f){
 if(!plugin||!f||!f->pixels||!f->width||!f->height||f->width>320||f->height>240||f->stride<f->width)return false;
 auto*p=self(static_cast<const AEffect*>(plugin));drawScreen(*f,p->engine.visual,effective(p->values()));return true;
}
static bool screenInput(const void* plugin,const sample_screen_input_t* input){
 if(!plugin||!input||input->kind!=SAMPLE_SCREEN_PUSH)return false;
 auto*e=const_cast<AEffect*>(static_cast<const AEffect*>(plugin));auto*p=self(e);const float value=get(e,Freeze)>=.5f?0.f:1.f;set(e,Freeze,value);
 if(p->host)p->host(e,audioMasterAutomate,Freeze,0,nullptr,value);
 p->redraw();return true;
}
static void screenControls(const void*,uint32_t ids[3]){ids[0]=Mode;ids[1]=Size;ids[2]=Mix;}
static const sample_screen_t Screen{screenDraw,screenInput,screenControls};
static VstIntPtr dispatch(AEffect* e,VstInt32 code,VstInt32 index,VstIntPtr value,void* ptr,float opt){
 auto*p=self(e);static constexpr const char* names[]={"Size","Density","Mix","Pitch","Spray","Pos","Freeze","Reverse","Width","Feedbk","Mode","Sync","Speed","Rate","Delay","Contour","Scatter","Quality",
 "PitRnd","Scale","Spread","Filter","Cutoff","Shape","Start","End","LFO Hz","LFO Pos","LFO Pit","LFO Siz","Preset","Morph","Zoom","Flip","LFO Off","Manual"};
 static_assert(sizeof(names)/sizeof(*names)==ParamCount);
 switch(code){
 case effOpen:p->screenHost=p->host&&p->host(e,audioMasterCanDo,0,0,(void*)SAMPLE_SCREEN_VST2_CANDO,0)==1;return 1;
 case effClose:delete p;return 1;
 case effSetSampleRate:if(std::isfinite(opt)&&opt>=8000&&opt<=192000&&p->rate!=opt){p->rate=opt;p->prepared=false;}return 1;
 case effSetBlockSize:return 1;
 case effMainsChanged:if(value&&!p->prepared){try{p->engine.prepare(p->rate);p->prepared=true;}catch(...){return 0;}}return 1;
 case effStartProcess:case effStopProcess:return 1;
 case effGetEffectName:str(ptr,"AM Grain 0.4.0",kVstMaxEffectNameLen);return 1;
 case effGetVendorString:str(ptr,"Am MOD",kVstMaxVendorStrLen);return 1;
 case effGetProductString:str(ptr,"AM Grain 0.4.0",kVstMaxProductStrLen);return 1;
 case effGetVendorVersion:return 400;
 case effGetVstVersion:return 2400;
 case effGetPlugCategory:return kPlugCategEffect;
 case effSetProgram:case effGetProgram:return 0;
 case effGetProgramName:case effGetProgramNameIndexed:str(ptr,"AM Grain 0.4.0",kVstMaxProgNameLen);return 1;
 case effGetParamName:if(index>=0&&index<int(ParamCount)){str(ptr,names[index],kVstMaxParamStrLen-1);return 1;}return 0;
 case effGetParamLabel:
  if(index>=int(PitchRandom)&&index<int(ParamCount)){
   const char*label=index==PitchRandom||index==PitchMod?"st":index==Cutoff||index==LfoRate?"Hz":
    index==Scale||index==Filter||index==Shape||index==Preset||index==Zoom||isButton(index)?"":"%";
   str(ptr,label,kVstMaxParamStrLen-1);return 1;
  }
  if(index<0||index>=int(ParamCount))return 0;
  str(ptr,index==Size?"ms":index==Density?"/s":index==Pitch?"st":index==Speed?"x":index==Delay&&get(e,Sync)<.5f?"ms":index==Freeze||(index>=int(Mode)&&index!=Contour)?"":"%",kVstMaxParamStrLen-1);return 1;
 case effGetParamDisplay:{if(index<0||index>=int(ParamCount)||!ptr)return 0;const float v=get(e,index);char text[32];
  switch(index){case Size:std::snprintf(text,sizeof text,"%.1f",duration(v));break;case Density:std::snprintf(text,sizeof text,"%.1f",density(v));break;case Pitch:std::snprintf(text,sizeof text,"%+.1f",pitch(v));break;case Mode: str(ptr,choice(v,5)==Stationary?"Pos":Modes[choice(v,5)],7);return 1;
  case Preset:str(ptr,Presets[choice(v,8)],7);return 1;
  case Zoom:str(ptr,ZoomNames[choice(v,2)],7);return 1;
  case PitchRandom:case PitchMod:std::snprintf(text,sizeof text,"%.1f",12*v);break;
  case Scale:str(ptr,Scales[choice(v,6)],7);return 1;
  case Spread:std::snprintf(text,sizeof text,"%.0f",200*v);break;
  case Filter:str(ptr,Filters[choice(v,2)],7);return 1;
  case Cutoff:std::snprintf(text,sizeof text,"%.0f",cutoffHz(v));break;
  case Shape:str(ptr,Envelopes[choice(v,3)],7);return 1;
  case LfoRate:std::snprintf(text,sizeof text,"%.2f",lfoHz(v));break;
  case PosMod:case SizeMod:std::snprintf(text,sizeof text,"%.0f",50*v);break;
  case Quality:str(ptr,Qualities[choice(v,2)],7);return 1;
  case Scatter:str(ptr,Shapes[choice(v,3)],7);return 1;
  case Speed:std::snprintf(text,sizeof text,"%+.2f",scanSpeed(v));break;
  case Contour:std::snprintf(text,sizeof text,"%+.0f",200*v-100);break;
  case Delay:if(get(e,Sync)<.5f){std::snprintf(text,sizeof text,"%.0f",delayMs(v));break;}[[fallthrough]];
  case Division:str(ptr,Divisions[choice(v,8)],7);return 1;
  case Flip:case LfoOff:case Manual:case Sync:case Freeze:std::snprintf(text,sizeof text,"%s",v>=.5f?"On":"Off");break;default:std::snprintf(text,sizeof text,"%.0f",v*100);}
  str(ptr,text,kVstMaxParamStrLen-1);return 1;}
 case effGetParameterProperties:if((isButton(index))&&ptr){auto*properties=static_cast<VstParameterProperties*>(ptr);*properties={};properties->flags=kVstParameterIsSwitch;str(properties->label,names[index],63);return 1;}return 0;
 case effCanBeAutomated:return index>=0&&index<int(ParamCount);
 case effSetBypass:p->bypass.store(value!=0,std::memory_order_relaxed);return 1;
 case effGetTailSize:return get(e,Freeze)>=.5f?0x7fffffff:VstIntPtr(p->rate*5);
 case effCanDo:if(ptr&&std::strcmp(static_cast<const char*>(ptr),SAMPLE_SCREEN_VST2_CANDO)==0)return 1;return 0;
 case effVendorSpecific:if(index==SAMPLE_SCREEN_VST2)return reinterpret_cast<VstIntPtr>(&Screen);return 0;
 default:return 0;
 }
}
static void process(AEffect* e,float**in,float**out,VstInt32 frames){
 if(frames<=0)return;
 auto*p=self(e);const auto values=effective(p->values());Clock clock;
 if(p->host&&values[Sync]>=.5f){
  auto*t=reinterpret_cast<const VstTimeInfo*>(p->host(e,audioMasterGetTime,0,kVstTempoValid|kVstPpqPosValid,nullptr,0));
  if(t&&(t->flags&kVstTempoValid)){
   clock.bpm=t->tempo;clock.beat=t->ppqPos;
   clock.playing=(t->flags&kVstTransportPlaying)&&(t->flags&kVstPpqPosValid);
  }
 }
 p->engine.process(in,out,unsigned(frames),values,p->bypass.load(std::memory_order_relaxed),clock);
 p->redrawSamples+=unsigned(frames);if(p->redrawSamples>=unsigned(p->rate/20)){p->redrawSamples=0;p->redraw();}
}
}
extern "C" __attribute__((visibility("default"))) AEffect* VSTPluginMain(audioMasterCallback host){
 try{
  auto*p=new amgrain::Plugin(host);auto&e=p->effect;e.magic=kEffectMagic;e.dispatcher=amgrain::dispatch;e.processReplacing=amgrain::process;
  e.setParameter=amgrain::set;e.getParameter=amgrain::get;e.numPrograms=1;e.numParams=amgrain::ParamCount;e.numInputs=2;e.numOutputs=2;
  e.flags=effFlagsCanReplacing;e.object=p;e.uniqueID=0x416d4772;e.version=400;return &e;
 }catch(...){return nullptr;}
}
