// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_joycon.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 using namespace ns2ui::joycon;
 assert(map(Side::Disconnected,~Bits{0}).game==0);
 assert(menuSlot(Side::Full,Side::Left)==0&&menuSlot(Side::Disconnected,Side::Right)==1);
 assert(menuSlot(Side::Disconnected,Side::Disconnected)==-1);
 assert(map(Side::Full,a|lsD|r).game==(a|lsD|r));
 assert(map(Side::Full,l|r|plus).pause);
 assert(map(Side::Left,down|left|right|up).game==(a|b|x|y));
 assert(map(Side::Right,x|a|y|b).game==(a|b|x|y));
 assert(map(Side::Left,lsD|lsL).game==(right|down));
 assert(map(Side::Right,rsU|rsR).game==(right|down));
 assert(map(Side::Left,lsU|lsR).game==(left|up));
 assert(map(Side::Right,rsD|rsL).game==(left|up));
 assert(map(Side::Left,minus|clickL|lsl|l|zl).game==(plus|minus|l|zl|zr));
 assert(map(Side::Right,plus|clickR|rsr|r|zr).game==(plus|minus|r|zl|zr));
 assert(map(Side::Left,clickL).ui==plus&&map(Side::Right,clickR).ui==minus);
 assert(!map(Side::Left,lsl|lsr).pause);
 for(auto side:{Side::Left,Side::Right}){
   auto chord=side==Side::Left?(lsl|lsr|clickL):(rsl|rsr|clickR);
   auto pad=map(side,chord);
   assert(pad.pause&&!pad.game&&!pad.ui);
 }
 std::puts("Sideways left/right mapping, rails, menu chord and disconnected slots passed");
}
