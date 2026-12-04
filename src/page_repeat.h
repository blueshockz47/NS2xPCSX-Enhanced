// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
namespace ns2ui {
class PageRepeat {
 int direction=0;
 bool blocked=false;
 std::uint64_t started=0,last=0;
public:
 static constexpr std::uint64_t delay=300000000ULL, interval=95000000ULL,
                                fastAfter=1050000000ULL, fastInterval=50000000ULL;
 void suspend(bool held){direction=0;blocked=held;}
 int step(bool left,bool right,std::uint64_t now){
   if(!left&&!right){suspend(false);return 0;}
   if(left&&right){suspend(true);return 0;}
   if(blocked)return 0;
   const int current=right?1:-1;
   if(direction!=current||now<last){direction=current;started=last=now;return direction;}
   const auto held=now-started;
   if(held<delay)return 0;
   const auto period=held>=fastAfter?fastInterval:interval;
   if(now-last<period)return 0;
   last=now;return direction;
 }
};
}
