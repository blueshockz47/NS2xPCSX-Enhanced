// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_settings_tabs.h"
#include "psx_ui_config.h"
#include "psx_xmb.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace ns2ui;
 using namespace ns2ui::xmb;
 assert(profile(0,false)==profile(9000000000ULL,false));
 assert(profile(0,true)==profile(loopNs,true));
 assert(profile(0,true)!=profile(loopNs/4,true));
 const auto old=UiConfig::parse("104121121",9);
 assert(old.theme==4&&old.enhanced&&old.waveMotion);
 auto changed=old;changed.waveMotion=false;
 assert(!UiConfig::parse(changed.line(),9).waveMotion);
 assert(UiConfig::parse("104121121x",9).waveMotion);
 std::array<int,11> seen{};
 for(int i=0;i<4;++i){
   const auto& t=settingsTabs[i];
   assert(t.count>0&&t.count<=5&&moveTab(i,1)==(i+1)%4&&moveTab(i,-1)==(i+3)%4);
   for(int j=0;j<t.count;++j)++seen.at(static_cast<int>(t.rows[j]));
 }
 for(int n:seen)assert(n==1);
 assert(settingsTabs[2].count==1&&settingsTabs[2].rows[0]==Setting::Pair);
 for(int phase=0;phase<36;++phase){
   auto p=profile(phase*1000000000ULL,true);
   for(int layer=0;layer<layers;++layer)for(int px=0;px<3840;++px){
     const auto b=sample(p,layer,(px+.5f)/3840);
     assert(b.center-b.width>120&&b.center+b.width<660);
     assert(b.width>0&&b.weight>=.5f&&b.weight<=1.f);
   }
 }
 std::puts("XMB wave loop, still mode, UI migration, safe bounds and Settings tabs passed");
}
