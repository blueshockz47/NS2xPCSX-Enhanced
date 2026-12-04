// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
namespace ns2ui {
struct GameRect { int x,y,w,h; };
constexpr const char* screenNames[]={"Full Screen","4:3 Fit","Integer"};
constexpr const char* topCropNames[]={"Off","2%","5%","8%"};
constexpr int topCropPercent[]={0,2,5,8};
inline int topCropRows(int mode,int sourceH){
 if(mode<0||mode>=4||sourceH<=1)return 0;
 return static_cast<int>(static_cast<long long>(sourceH)*topCropPercent[mode]/100);
}
inline GameRect gameRect(int mode,int sourceW,int sourceH) {
 if(mode==0)return {0,0,1280,720};
 if(mode==2&&sourceW>0&&sourceH>0){
   const int k=std::min(1280/sourceW,720/sourceH);
   if(k>=1)return {(1280-sourceW*k)/2,(720-sourceH*k)/2,sourceW*k,sourceH*k};
 }
 return {160,0,960,720};
}
}
