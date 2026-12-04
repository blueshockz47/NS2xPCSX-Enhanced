// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_video.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(){
 ns2ui::ScalePlan scaler;
 for (const int iw:{256,320,640,1024}) for(const int ih:{224,240,480,1024})
 for(const int w:{320,960,1280})for(const int h:{480,719,720}){
   const int stride=w+8;
   std::vector<uint32_t> src(iw*ih),dst(stride*h,0x12345678);
   for(size_t i=0;i<src.size();++i)src[i]=0xFF000000|i;
   assert(scaler.draw(src.data(),iw,ih,dst.data(),stride,w,h));
   for(int y=0;y<h;++y)for(int x=0;x<stride;++x){
     const auto expected=x<w?src[(y*ih/h)*iw+x*iw/w]:0x12345678;
     assert(dst[y*stride+x]==expected);
   }
 }
 assert(!scaler.draw(nullptr,320,240,nullptr,1280,1280,720));
 std::cout<<"Scale plan: 144 pixel-exact size combinations and stride padding passed\n";
}
