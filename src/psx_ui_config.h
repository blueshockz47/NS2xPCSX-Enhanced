// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <string_view>

namespace ns2ui {
struct UiConfig {
 bool grid=true,sound=true,bilinear=false,fps=false;
 int theme=1,screen=1,topCrop=0;
 bool enhanced=false,waveMotion=true;
 static UiConfig parse(std::string_view s,int themes){
   UiConfig c;
   if(s.size()<3||s.size()>10)return c;
   auto flag=[&](size_t index,bool fallback){
     return s.size()>index&&(s[index]=='0'||s[index]=='1')?s[index]=='1':fallback;
   };
   c.grid=flag(0,c.grid);c.sound=flag(1,c.sound);
   if(s[2]>='0'&&s[2]-'0'<themes)c.theme=s[2]-'0';
   // Index 3 was the touch toggle. Ignore it; search is always touch-enabled.
   if(s.size()>=5&&s[4]>='0'&&s[4]<='2')c.screen=s[4]-'0';
   c.bilinear=flag(5,c.bilinear);c.fps=flag(6,c.fps);
   if(s.size()>=8&&s[7]>='0'&&s[7]<='3')c.topCrop=s[7]-'0';
   c.enhanced=flag(8,c.enhanced);c.waveMotion=flag(9,c.waveMotion);
   return c;
 }
 std::string line()const{
   return {char('0'+grid),char('0'+sound),char('0'+theme),'1',
           char('0'+screen),char('0'+bilinear),char('0'+fps),char('0'+topCrop),char('0'+enhanced),char('0'+waveMotion)};
 }
};
}
