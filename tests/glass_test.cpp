// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_glass.h"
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
 std::puts("Glass UI: geometry, gameplay isolation, fallback and render budgets passed");
}
