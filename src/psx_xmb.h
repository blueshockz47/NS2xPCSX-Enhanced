// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace ns2ui::xmb {
inline constexpr int samples=161;
inline constexpr int layers=4;
inline constexpr std::uint64_t loopNs=36000000000ULL;
struct Ribbon {float center,width,weight;};
using Profile=std::array<std::array<float,samples>,layers>;
inline Profile profile(std::uint64_t stamp,bool motion){
 const float phase=motion?float(stamp%loopNs)/float(loopNs)*6.28318530718f:0.f;
 Profile out{};
 for(int i=0;i<samples;++i){
   const float u=float(i)/float(samples-1);
   const float arch=82.f*std::sin(u*3.48f-0.58f)+32.f*std::sin(u*6.f+.53f);
   const float motion1=38.f*std::sin(u*4.5f-phase);
   const float motion2=19.f*std::sin(u*9.f+phase);
   const float center=503.f-arch+motion1+motion2;
   for(int l=0;l<layers;++l)
     out[l][i]=center+(l-1.5f)*(19.f+12.f*std::sin(u*4.9f+phase+.3f))
       +l*5.f*std::sin(u*7.f-phase+.7f);
 }
 return out;
}
inline Ribbon sample(const Profile& p,int layer,float u){
 const float x=std::clamp(u,0.f,1.f)*(samples-1);
 const int i=std::min(samples-2,int(x));
 const float t=x-i;
 const float center=p[layer][i]+(p[layer][i+1]-p[layer][i])*t;
 return {center,6.f+u*5.f+layer*2.7f,.52f+.48f*u};
}
}
