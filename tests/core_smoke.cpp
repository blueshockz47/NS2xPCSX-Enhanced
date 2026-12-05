// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_core.h"
#include <cassert>
#include <cstring>
#include <iostream>
// Host-only exports let the test poll the same PS1 port response as a game.
extern "C" unsigned char PAD1_startPoll();
extern "C" unsigned char PAD2_startPoll();
extern "C" unsigned char PAD1_poll(unsigned char,int*);
extern "C" unsigned char PAD2_poll(unsigned char,int*);
static unsigned padPressed(unsigned port){
 const auto start=port==0?PAD1_startPoll:PAD2_startPoll;
 const auto poll=port==0?PAD1_poll:PAD2_poll;
 int more=0;
 assert(start()==0xff);
 assert(poll(0x42,&more)==0x41&&more); // Standard digital PS1 pad
 assert(poll(0,&more)==0x5a&&more);
 const unsigned low=poll(0,&more);
 const unsigned high=poll(0,&more);
 return (low|(high<<8))^0xffffu;
}
int main(int argc,char** argv){
 assert(argc==3||argc==4);
 const bool enhanced=argc==4;
 std::string err;
 if(!psx::open(argv[1],argv[2],argv[2],err,enhanced)){std::cerr<<err<<'\n';return 1;}
 unsigned frames=0;size_t audio=0;
 for(unsigned i=0;i<60;++i){
   psx::tick({});const auto& pic=psx::picture();
   if(pic.w&&pic.h){assert(pic.pixels.size()==pic.w*pic.h);++frames;}
   audio+=psx::audio().size()/2;
 }
 psx::Pad one{},two{};
 one.digital=(1u<<RETRO_DEVICE_ID_JOYPAD_B)|(1u<<RETRO_DEVICE_ID_JOYPAD_RIGHT);
 two.digital=(1u<<RETRO_DEVICE_ID_JOYPAD_A)|(1u<<RETRO_DEVICE_ID_JOYPAD_LEFT);
 psx::tick(one,two);
 const unsigned first=(1u<<14)|(1u<<5),second=(1u<<13)|(1u<<7);
 assert(padPressed(0)==first&&padPressed(1)==second);
 psx::tick(two,one);
 assert(padPressed(0)==second&&padPressed(1)==first);
 psx::tick({},two);
 assert(padPressed(0)==0&&padPressed(1)==second);
 psx::tick(one);
 assert(padPressed(0)==first&&padPressed(1)==0);
 std::cout<<"PCSX serial polling: both ports, swapped masks and released inputs passed\n";
 const auto& picture=psx::picture();
 assert(picture.w==(enhanced?640u:320u)&&picture.h==(enhanced?480u:240u));
 std::cout<<"PCSX GPU rendered "<<picture.w<<"x"<<picture.h<<(enhanced?" at 2x":" at native resolution")<<'\n';
 const auto* ram=static_cast<const unsigned char*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
 assert(ram&&retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)>0x1237);
 assert(std::memcmp(ram+0x1234,"\x78\x56\x34\x12",4)==0);
 assert(frames>0&&audio>1000);
 assert(psx::memoryCard()&&psx::memoryCardSize()==128*1024);
 std::vector<uint8_t> state;assert(psx::saveState(state));assert(psx::loadState(state));
 const auto baselineByte=ram[0x1238];
 const bool iso=std::string(argv[1]).find(".iso")!=std::string::npos;
 assert(psx::discSerial()==(iso?"ZZZZ12345":""));
 psx::applyCheats({"30200000+0042","D0001234+5678+80001236+BEEF","30001238+004A"});
 psx::tick({});
 assert(ram[0x1236]==0xEF&&ram[0x1237]==0xBE&&ram[0x1238]==0x4A);
 psx::applyCheats({});
 assert(psx::loadState(state));
 psx::tick({});
 assert(ram[0x1236]==0x34&&ram[0x1237]==0x12&&ram[0x1238]==baselineByte);
 psx::close();assert(!psx::active()&&psx::picture().pixels.empty());
 std::cout<<"PCSX interpreter and frontend: guest code, "<<frames<<" video frames, "<<audio
          <<" audio frames, memory card and state round-trip passed\n";
}
