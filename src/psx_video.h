// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ns2ui {
class ScalePlan {
 std::array<int,1280> columns{};
 std::array<int,720> rows{};
 int inW=0,inH=0,outW=0,outH=0;
 public:
 bool draw(const uint32_t* src,int iw,int ih,uint32_t* dst,size_t stride,int ow,int oh){
   if(!src||!dst||iw<=0||iw>1024||ih<=0||ih>1024||ow<=0||ow>1280||oh<=0||oh>720||
       stride<static_cast<size_t>(ow))return false;
   if(iw!=inW||ih!=inH||ow!=outW||oh!=outH){
     for(int x=0;x<ow;++x)columns[x]=x*iw/ow;
     for(int y=0;y<oh;++y)rows[y]=y*ih/oh;
     inW=iw;inH=ih;outW=ow;outH=oh;
   }
   for(int y=0;y<oh;++y){
     auto* row=dst+y*stride;
     const auto* source=src+rows[y]*iw;
     if(y&&rows[y]==rows[y-1])std::memcpy(row,row-stride,ow*sizeof(uint32_t));
     else if(iw==ow)std::memcpy(row,source,ow*sizeof(uint32_t));
     else for(int x=0;x<ow;++x)row[x]=source[columns[x]];
   }
   return true;
 }
};
}
