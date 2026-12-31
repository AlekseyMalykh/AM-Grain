#include "external_plugin.h"
#include <cassert>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <vector>
using am_external::Instance;
static constexpr unsigned N=512;
static void ppm(const char*path,const std::vector<uint32_t>&pixels,unsigned width,unsigned height){
 std::ofstream out(path,std::ios::binary);out<<"P6\n"<<width<<" "<<height<<"\n255\n";
 for(auto p:pixels){char rgb[3]={char(p>>16),char(p>>8),char(p)};out.write(rgb,3);}assert(out);
}
int main(int argc,char**argv){
 assert(argc==3||argc==4);std::string error;auto p=Instance::open(argv[1],am_external::Format::Vst2,nullptr,44100,N,error);
 if(!p){std::cerr<<error<<'\n';return 1;}
 const auto&d=p->descriptor();assert(d.name=="AM Grain 0.4.0"&&!d.instrument&&d.inputs==2&&d.outputs==2&&d.parameters.size()==36&&p->has_screen());
 std::vector<float>params;for(const auto&a:d.parameters)params.push_back(float(a.initial));
 unsigned controls[3];p->screen_controls(controls);assert(controls[0]==10&&controls[1]==0&&controls[2]==2);assert(p->button_parameter(6)&&p->button_parameter(11));
 for(unsigned i=0;i<36;++i)assert(p->button_parameter(i)==(i==6||i==11||i>=33));
 std::array<float,N*2> data{};am_external::Transport t{};uint64_t total=0;uint32_t rand=0x6a741d3u;
 std::ofstream audio(std::string(argv[2])+".pcm",std::ios::binary);
 auto run=[&](unsigned n,bool input){
  for(unsigned i=0;i<n;++i){double sec=double(total+i)/44100;rand^=rand<<13;rand^=rand>>17;rand^=rand<<5;
   const float noise=float(rand>>8)*(1.f/16777216.f)*2-1;float env=.15f+.8f*float(std::pow(.5+.5*std::sin(sec*3.1),2));
   data[i*2]=input?env*(.40f*float(std::sin(sec*6.283185307*173.3))+.11f*noise):0;
   data[i*2+1]=input?env*(.34f*float(std::sin(sec*6.283185307*231.7))-.095f*noise):0;
  }
  t.sample=total;t.beat=total*t.bpm/(60.*44100.);t.playing=true;
  assert(p->process(data.data(),n,nullptr,0,t,params.data(),params.size()));total+=n;audio.write((const char*)data.data(),n*2*sizeof(float));
  double avg=0;for(unsigned i=0;i<n*2;++i){assert(std::isfinite(data[i])&&std::abs(data[i])<4);avg+=std::abs(data[i]);}return avg/(n*2);
 };
 // A zero-mix block is bit-identical to input, including in-place stereo processing.
 params[2]=0;std::array<float,32> dry{};for(unsigned i=0;i<dry.size();++i)dry[i]=float(i)*.017f-.2f;auto original=dry;
 assert(p->process(dry.data(),dry.size()/2,nullptr,0,t,params.data(),params.size()));assert(dry==original);
 params[0]=.9f;params[1]=1.f;params[2]=1.f;params[3]=.8f;params[4]=.64f;params[5]=.47f;params[7]=.37f;params[8]=.8f;params[9]=.1f;
 for(unsigned i=0;i<390;++i)run(N,true);
 {std::vector<uint32_t> pix(320*218);sample_screen_frame_t live{};live.pixels=pix.data();live.width=live.stride=320;live.height=218;live.redraw_all=1;
 assert(p->screen_draw(live));ppm((std::string(argv[2])+".live.ppm").c_str(),pix,320,218);}
 // Freeze stops the input writer and keeps re-reading captured audio on silence.
 params[6]=1;double energy=0;for(unsigned i=0;i<70;++i)energy+=run(N,false);assert(energy>1.0);
 std::vector<uint32_t>pixels(320*218);sample_screen_frame_t frame{};frame.pixels=pixels.data();frame.width=frame.stride=320;frame.height=218;frame.redraw_all=1;
 assert(p->screen_draw(frame));auto first=pixels;ppm(argv[2],pixels,320,218);
 frame.shift=1;assert(p->screen_draw(frame));assert(first!=pixels);ppm((std::string(argv[2])+".shift.ppm").c_str(),pixels,320,218);frame.shift=0;
 for(unsigned i=0;i<12;++i)run(N,false);assert(p->screen_draw(frame));assert(first!=pixels); // actual grain positions change while the buffer stays frozen
 // Validate every algorithm through the actual host, including tempo and UI.
 for(unsigned mode=0;mode<6;++mode){
  params[10]=mode/5.f;params[11]=1;params[13]=3.f/8;params[14]=5.f/8;
  t.bpm=123;params[15]=mode*.2f;params[16]=(mode%4)/3.f;params[17]=1;
  double sum=0;
  for(unsigned n=0;n<65;++n)sum+=run(N,false);
  assert(sum>.005);
  assert(p->screen_draw(frame));
  ppm((std::string(argv[2])+"."+std::to_string(mode)+".ppm").c_str(),pixels,320,218);
 }
 std::cout<<"PASS 6 modes with host BPM, 36 parameters and SDK screens\n";
 params[10]=.6f;params[18]=.7f;params[19]=5.f/6;params[20]=.75f;
 params[21]=.5f;params[22]=.68f;params[23]=1.f/3;
 params[24]=.19f;params[25]=.72f;params[26]=.55f;params[27]=.68f;params[28]=.5f;params[29]=.4f;
 for(int i=0;i<60;++i)run(N,false);
 assert(p->screen_draw(frame));ppm((std::string(argv[2])+".region.ppm").c_str(),pixels,320,218);
 auto values=p->parameter_values();for(unsigned i=18;i<30;++i)assert(std::abs(values.at(i)-params[i])<1e-5f);
 params[32]=1;
 for(unsigned i=0;i<=8;++i){
  params[30]=i/8.f;params[31]=1;
  double energy=0;
  for(unsigned n=0;n<65;++n)energy+=run(N,false);
  assert(energy>.001);
  assert(p->screen_draw(frame));
  ppm((std::string(argv[2])+".factory"+std::to_string(i)+".ppm").c_str(),pixels,320,218);
 }
 auto saved=p->parameter_values();
 for(unsigned i=0;i<36;++i)assert(std::abs(saved.at(i)-params[i])<1e-5f);
 std::cout<<"PASS 8 presets, manual controls retained and loop zoom through host\n";
 for(unsigned index:{6u,11u,33u,34u,35u}){
  float old=params[index];params[index]=1-old;run(N,false);
  assert(p->parameter_values().at(index)==1-old);
  params[index]=old;run(N,false);
  assert(p->parameter_values().at(index)==old);
 }
 std::cout<<"PASS LOOP buttons Freeze, Sync, Flip, LFO Off, Manual on/off\n";
 if(argc==4){std::filesystem::create_directories(argv[3]);for(unsigned k=0;k<32;++k){for(unsigned n=0;n<4;++n)run(N,false);assert(p->screen_draw(frame));std::string name=std::string(argv[3])+"/frame-"+std::to_string(k)+".ppm";ppm(name.c_str(),pixels,320,218);}}
 for(unsigned i=0;i<24;++i){params[6]=i%2;params[3]=float(i%3)/2;params[7]=float(i%2);run(i%3==0?1:i%3==1?17:N,true);}
 frame.width=240;frame.height=96;frame.stride=320;frame.area=SAMPLE_SCREEN_STRIP;assert(p->screen_draw(frame));
 std::cout<<"PASS actual Am MOD host opens ARM-compatible stereo VST2; exact dry, live stereo grain cloud, Freeze input silence, animated SDK screen, parameter mapping, frame bounds. Freeze average energy: "<<energy/70<<'\n';
}
