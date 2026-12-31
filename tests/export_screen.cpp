// Lossless export of the exact Sample SDK framebuffer, without host overlays.
#include "lodepng.h"
#include <fstream>
#include <vector>
#include <string>
int main(int argc,char**argv){
 if(argc!=3)return 1;
 std::ifstream in(argv[1],std::ios::binary);
 unsigned w,h,top;std::string magic;
 if(!(in>>magic>>w>>h>>top)||magic!="P6"||w!=320||h!=218||top!=255)return 2;
 in.get();std::vector<unsigned char> data(w*h*3);
 if(!in.read(reinterpret_cast<char*>(data.data()),data.size()))return 3;
 return lodepng::encode(argv[2],data,w,h,LCT_RGB);
}
