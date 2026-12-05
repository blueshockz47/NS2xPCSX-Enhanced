// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_glass.h"
#include "pad_mark.h"
#include "header_layout.h"
#include <cassert>
#include <cstdio>
int main() {
 using namespace ns2ui;
 for(int option=0;option<3;++option){
   assert(libraryPixels(option,false,false).standard());
   assert(libraryPixels(option,true,true).standard()); // Keep the game path untouched.
   assert(libraryPixels(option,true,false,true).standard());
 }
 for(int i=1;i<3;++i){
   const auto p=libraryPixels(i,true,false);
   const int expected=i+1;
   assert(p.w==1280*expected&&p.h==720*expected);
   assert(p.x(130)==130*expected&&p.y(43)==43*expected&&p.font(21)==21*expected);
   assert(p.x(1280)==p.w&&p.y(720)==p.h);
   assert(refreshHz(p)<60);
 }
 assert(libraryPixels(999,true,false).standard());
 static_assert(padmark::x+padmark::w<117 && padmark::y+padmark::h<74);
 for(int scale=1;scale<=3;scale++){
   assert(padmark::coverage(0,scale)==128);
   assert(padmark::coverage(-1,scale)==255);
   assert(padmark::coverage(1,scale)==0);
 }
 assert(padmark::shell(10.5f,35)<0 && padmark::shell(64.5f,35)<0);
 assert(padmark::shell(37.5f,19)<0 && padmark::shell(37.5f,40)>0);
 for(int y=0;y<padmark::h;++y)for(int x=0;x<padmark::w;++x)
   assert(std::abs(padmark::shell(x+.5f,y+.5f)-padmark::shell(padmark::w-x-.5f,y+.5f))<.001f);
 std::puts("Glass UI: geometry, gameplay isolation, fallback and render budgets passed");
}
