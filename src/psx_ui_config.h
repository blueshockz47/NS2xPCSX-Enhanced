// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <string_view>

namespace ns2ui {
struct UiConfig {
 bool grid=true,sound=true,touch=true,bilinear=false,fps=false;
 int theme=1,screen=1;
 static UiConfig parse(std::string_view s,int themes){
   UiConfig c;
   if(s.size()<3||s.size()>7)return c;
   auto flag=[&](size_t index,bool fallback){
     return s.size()>index&&(s[index]=='0'||s[index]=='1')?s[index]=='1':fallback;
   };
   c.grid=flag(0,c.grid);c.sound=flag(1,c.sound);
   if(s[2]>='0'&&s[2]-'0'<themes)c.theme=s[2]-'0';
   c.touch=flag(3,c.touch);
   if(s.size()>=5&&s[4]>='0'&&s[4]<='2')c.screen=s[4]-'0';
   c.bilinear=flag(5,c.bilinear);c.fps=flag(6,c.fps);
   return c;
 }
 std::string line()const{
   return {char('0'+grid),char('0'+sound),char('0'+theme),char('0'+touch),
           char('0'+screen),char('0'+bilinear),char('0'+fps)};
 }
};
}
