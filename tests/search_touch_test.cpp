// SPDX-License-Identifier: GPL-2.0-or-later
#include "touch_gate.h"
#include "psx_ui_config.h"
#include <cassert>
#include <cstdio>

int main(){
 using namespace ns2ui;
 SearchTouch touch;
 std::uint64_t t=20000000;
 const int x=SearchBar.x+15,y=searchTop+15;
 auto step=[&](unsigned n,unsigned id,int px,int py){
   t+=16000000;return touch.sample(n,id,px,py,t);
 };
 auto release=[&]{return step(0,0,0,0);};
 assert(!step(1,2,x,y)&&!release());  // opening with finger down
 assert(!step(1,3,x,y)&&!step(1,3,x+4,y+2)&&release()&&!release());
 assert(!step(1,4,50,175)&&!release());  // game row
 assert(!step(1,5,1110,693)&&!release());  // exit
 assert(!step(1,6,x,y)&&!step(1,6,x+60,y)&&!step(1,6,x,y)&&!release());
 assert(!step(1,7,SearchBar.x+1,y)&&!step(1,7,SearchBar.x-1,y)&&!release());
 assert(!step(1,8,x,y)&&!step(2,8,x,y)&&!step(1,8,x,y)&&!release());
 assert(!step(1,9,x,y)&&!step(1,10,x,y)&&!release());
 assert(!step(1,11,x,y));touch.suspend();
 assert(!step(1,11,x,y)&&!release());  // controller, menu, or keyboard intervenes
 assert(!step(1,12,x,y));t+=500000000;assert(!release());
 assert(!step(1,13,x,y)&&release());  // new tap recovers after rejection
 for(int py=0;py<720;++py)for(int px=0;px<1280;++px)if(!hitSearch(px,py)){
   assert(!step(1,14,px,py)&&!release());
 }
 const auto old=UiConfig::parse("1040211210",9); // retired touch flag was off
 assert(old.theme==4&&old.screen==2&&old.bilinear&&old.fps&&old.topCrop==2&&old.enhanced&&!old.waveMotion);
 assert(old.line()=="1041211210");  // all other saved fields are unchanged
 std::puts("Search-only touch, controller priority and legacy settings migration passed");
}
