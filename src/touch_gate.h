// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <cstdlib>

namespace ns2ui {
enum class TouchAction { None, Select, Launch, PageNext, PagePrevious };
struct TouchEvent { TouchAction action=TouchAction::None; int row=-1; };
class TouchGate {
  bool armed=false, down=false;
  int sx=0,sy=0,startRow=-1,lastRow=-1;
  int x=0,y=0;
  uint64_t beganAt=0,lastTapAt=0;
public:
  void suspend() { armed=false; down=false; lastRow=-1; }
  TouchEvent sample(unsigned contacts,int xx,int yy,int row,uint64_t ns) {
    if(contacts>1){suspend();return {};}
    if(!contacts&&!armed){armed=true;return {};}
    if(!armed)return {};
    if(contacts==1){
      if(!down){down=true;sx=xx;sy=yy;startRow=row;beganAt=ns;}
      x=xx;y=yy;return {};
    }
    if(!down)return {};
    down=false;
    const int dx=x-sx,dy=y-sy;
    if(std::abs(dx)>84||std::abs(dy)>84){
      const auto shift=std::abs(dx)>std::abs(dy)?dx:dy;
      lastRow=-1;
      return {shift<0?TouchAction::PageNext:TouchAction::PagePrevious,-1};
    }
    if(std::abs(dx)>24||std::abs(dy)>24||startRow<0||ns<beganAt||ns-beganAt>420000000ULL){
      lastRow=-1;return {};
    }
    if(startRow==lastRow&&ns>=lastTapAt&&ns-lastTapAt<420000000ULL){
      lastRow=-1;return {TouchAction::Launch,startRow};
    }
    lastRow=startRow;lastTapAt=ns;
    return {TouchAction::Select,startRow};
  }
};
}
