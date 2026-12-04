// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_core.h"
#include <cassert>
#include <cstring>
#include <iostream>
int main(int argc,char** argv){
 assert(argc==3);
 std::string err;
 if(!psx::open(argv[1],argv[2],argv[2],err)){std::cerr<<err<<'\n';return 1;}
 unsigned frames=0;size_t audio=0;
 for(unsigned i=0;i<60;++i){
   psx::tick({});const auto& pic=psx::picture();
   if(pic.w&&pic.h){assert(pic.pixels.size()==pic.w*pic.h);++frames;}
   audio+=psx::audio().size()/2;
 }
 const auto* ram=static_cast<const unsigned char*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
 assert(ram&&retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)>0x1237);
 assert(std::memcmp(ram+0x1234,"\x78\x56\x34\x12",4)==0);
 assert(frames>0&&audio>1000);
 assert(psx::memoryCard()&&psx::memoryCardSize()==128*1024);
 std::vector<uint8_t> state;assert(psx::saveState(state));assert(psx::loadState(state));
 psx::close();assert(!psx::active()&&psx::picture().pixels.empty());
 std::cout<<"PCSX interpreter and frontend: guest code, "<<frames<<" video frames, "<<audio
          <<" audio frames, memory card and state round-trip passed\n";
}
