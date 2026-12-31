// Compile against Am MOD's actual private button and bank mapping helpers.
#include "external_plugin_ui.cc"
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==2);
 std::string err;
 auto p=am_external::Instance::open(argv[1],am_external::Format::Vst2,nullptr,44100,256,err);
 assert(p);
 auto buttons=button_bindings(p.get(),nullptr);
 auto values=p->parameter_values();
 assert(buttons.size()==5&&values.size()==36);
 unsigned expected[]={6,11,33,34,35};
 for(unsigned i=0;i<5;++i){
  am_external_button b{};
  assert(button_info(p.get(),nullptr,values.data(),values.size(),buttons,i,&b));
  assert(b.enabled&&b.steps==2&&b.parameter==expected[i]&&b.kind==AM_EXTERNAL_TOGGLE);
  std::cout<<"Loop + pad "<<i+1<<" = "<<b.name<<"\n";
 }
 auto controls=screen_bindings(p.get());
 assert(controls.size()==36);
 for(unsigned i=18;i<36;++i)assert(controls[i]==i);
 std::cout<<"PASS 6 banks and 5 Am MOD LOOP pads\n";
}
