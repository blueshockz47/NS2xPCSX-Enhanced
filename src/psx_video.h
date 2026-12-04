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

namespace ns2ui {
// Virtual 2x raster with a bilinear sample at each pixel center, then nearest
// presentation to the selected viewport. Only two horizontal rows are staged.
class Bilinear2xPlan {
 struct Tap {int base,neighbor;};
 std::array<Tap,1280> xs{};
 std::array<Tap,720> ys{};
 std::array<std::array<uint32_t,1280>,2> horizontal{};
 int inW=0,inH=0,outW=0,outH=0;
 static Tap tap(int index,int in,int out){
   const int q=index*(2*in)/out,b=q/2;
   const int n=b+(q%2?1:-1);
   return {b,n<0?0:n>=in?in-1:n};
 }
 static uint32_t mix(uint32_t a,uint32_t b){
   constexpr uint32_t rb=0x00ff00ff,g=0x0000ff00;
   return 0xff000000|(((3*(a&rb)+(b&rb)+0x00020002)>>2)&rb)
                    |(((3*(a&g)+(b&g)+0x00000200)>>2)&g);
 }
 public:
 bool draw(const uint32_t* src,int iw,int ih,uint32_t* dst,size_t stride,int ow,int oh){
   if(!src||!dst||iw<=0||iw>1024||ih<=0||ih>1024||ow<=0||ow>1280||oh<=0||oh>720||
       stride<static_cast<size_t>(ow))return false;
   if(iw!=inW||ih!=inH||ow!=outW||oh!=outH){
     for(int x=0;x<ow;++x)xs[x]=tap(x,iw,ow);
     for(int y=0;y<oh;++y)ys[y]=tap(y,ih,oh);
     inW=iw;inH=ih;outW=ow;outH=oh;
   }
   int staged[2]={-1,-1};
   auto hrow=[&](int row){
     const int slot=row&1;
     auto* px=horizontal[slot].data();
     if(staged[slot]!=row){
       const auto* in=src+row*iw;
       for(int x=0;x<ow;++x)px[x]=mix(in[xs[x].base],in[xs[x].neighbor]);
       staged[slot]=row;
     }
     return px;
   };
   for(int y=0;y<oh;++y){
     auto* out=dst+y*stride;
     if(y&&ys[y].base==ys[y-1].base&&ys[y].neighbor==ys[y-1].neighbor){
       std::memcpy(out,out-stride,ow*sizeof(uint32_t));continue;
     }
     const auto* a=hrow(ys[y].base);
     if(ys[y].base==ys[y].neighbor){std::memcpy(out,a,ow*sizeof(uint32_t));continue;}
     const auto* b=hrow(ys[y].neighbor);
     for(int x=0;x<ow;++x)out[x]=mix(a[x],b[x]);
   }
   return true;
 }
};

class FpsCounter {
 uint64_t since=0;
 unsigned count=0;
 double value=0;
 public:
 void reset(){since=0;count=0;value=0;}
 void frame(uint64_t now){
   if(!since||now<since){reset();since=now;return;}
   ++count;
   const auto elapsed=now-since;
   if(elapsed>=1000000000ULL){
     value=count*1000000000.0/elapsed;
     count=0;since=now;
   }
 }
 double fps() const{return value;}
};
}
