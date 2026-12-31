#include "external_plugin_runtime.h"
#include "mixer_model.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdlib>
int main(int argc,char**argv){
 assert(argc==7);
 am_external::CatalogOptions opt;
 opt.card_root=argv[1];opt.cache_root=argv[2];opt.probe={"qemu-aarch64","-L",argv[3],argv[4]};
 assert(am_external::start_catalog(opt));
 for(int i=0;i<4000&&am_external_scan_status()==1;++i){
  am_external_tick();std::this_thread::sleep_for(std::chrono::milliseconds(5));
 }
 if(am_external_scan_status()!=2)std::cerr<<am_external_error()<<"\n";
 assert(am_external_scan_status()==2);
 const bool save=!std::strcmp(argv[5],"save");
 unsigned count=am_external_catalog_count();
 assert(count==2);
 unsigned previous=0;
 mixer_project project{};mixer_defaults(&project);
 auto&fx=project.track[0].fx;
 fx.count=2;
 for(unsigned i=0;i<count;++i){
  const auto*entry=am_external_catalog_at(i);
  std::cout<<entry->name<<std::endl;
  unsigned slot=std::strstr(entry->name,"0.4.0")?1:0;
  if(!slot)previous=entry->count;
  assert(slot?entry->count==36:(previous==18||previous==30));
  assert(!fx.stage[slot].external_state);
  assert(am_external_catalog_stage(i,44100,&fx.stage[slot]));
 }
 std::string file=argv[6];
 std::ifstream saved(file,std::ios::binary);
 if(!save){
  std::string data{std::istreambuf_iterator<char>(saved),{}};
  assert(am_external_project_decode(data.data(),data.size()));
 }
 if(!save){
  std::ifstream input(file+".model",std::ios::binary);
  std::string model{std::istreambuf_iterator<char>(input),{}};
  project={};
  assert(mixer_decode(model.data(),model.size(),&project)==MIXER_OK&&fx.count==2);
 }
 for(unsigned i=0;i<count;++i){
  auto&stage=fx.stage[i];
  assert(stage.kind==FX_STAGE_EXTERNAL);
  for(unsigned j=0;j<(i?36u:previous);++j){
   float val=(j==6||j==11||j>=33)?float(i):float(1+j+30*i)/68;
   if(save)assert(am_external_stage_set(&stage,j,val));
   assert(am_external_stage_value(stage.external_state,j)==val);
  }
  assert(am_external_stage_available(stage.external_state));
 }
 if(save){
  size_t size=0;
  assert(mixer_encode(&project,nullptr,0,&size)==MIXER_OK);
  std::vector<char> model(size+1);
  assert(mixer_encode(&project,model.data(),model.size(),nullptr)==MIXER_OK);
  std::ofstream output(file+".model",std::ios::binary);assert(output.write(model.data(),size));
  char*data=nullptr;size_t bytes=0;
  assert(am_external_project_encode(&project,&data,&bytes));
  std::ofstream stream(file,std::ios::binary);assert(stream.write(data,bytes));std::free(data);
 }
 std::cout<<"PASS Am MOD external project "<<argv[5]<<" 2 slots, "<<previous<<" + 36 parameters\n";
}
