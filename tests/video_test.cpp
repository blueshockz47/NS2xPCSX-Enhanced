// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_video.h"
#include "psx_ui_config.h"
#include "screen_size.h"
#include <cmath>
#include <algorithm>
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
 ns2ui::Bilinear2xPlan filter;
 auto blend=[](uint32_t a,uint32_t b){
   uint32_t result=0xff000000;
   for(unsigned shift:{0u,8u,16u})result|=((3*((a>>shift)&255)+((b>>shift)&255)+2)/4)<<shift;
   return result;
 };
 for(const int iw:{1,2,3,320,640})for(const int ih:{1,2,5,240,480})
 for(const int w:{2,7,960})for(const int h:{2,13,720}) {
   const int stride=w+3;
   std::vector<uint32_t> src(iw*ih),dst(stride*h,0xdeadbeef);
   for(size_t i=0;i<src.size();++i)src[i]=0xff000000u|((i*7907)&0x00ffffffu);
   assert(filter.draw(src.data(),iw,ih,dst.data(),stride,w,h));
   for(int y=0;y<h;++y)for(int x=0;x<w;++x){
     const int vx=x*iw*2/w,vy=y*ih*2/h,ax=vx/2,ay=vy/2;
     const int bx=std::clamp(ax+(vx%2?1:-1),0,iw-1),by=std::clamp(ay+(vy%2?1:-1),0,ih-1);
     assert(dst[y*stride+x]==blend(blend(src[ay*iw+ax],src[ay*iw+bx]),blend(src[by*iw+ax],src[by*iw+bx])));
   }
   for(int y=0;y<h;++y)for(int x=w;x<stride;++x)assert(dst[y*stride+x]==0xdeadbeef);
 }
 ns2ui::FpsCounter fps;
 for(int i=0;i<=50;++i)fps.frame(1+i*20000000ULL);
 assert(std::abs(fps.fps()-50)<0.001);
 fps.reset();assert(fps.fps()==0);
 for(int i=0;i<=40;++i)fps.frame(2000000000ULL+i*25000000ULL);
 assert(std::abs(fps.fps()-40)<0.001);
 auto old=ns2ui::UiConfig::parse("10412",9);
 assert(old.grid&&!old.sound&&old.theme==4&&old.touch&&old.screen==2&&!old.bilinear&&!old.fps);
 old.bilinear=old.fps=true;
 auto restored=ns2ui::UiConfig::parse(old.line(),9);
 assert(restored.bilinear&&restored.fps&&restored.waveMotion&&restored.line()=="1041211001");
 assert(ns2ui::UiConfig::parse("",9).theme==1);
 auto legacy=ns2ui::UiConfig::parse("1041211",9);
 assert(legacy.bilinear&&legacy.fps&&!legacy.enhanced&&legacy.topCrop==0);
 legacy.topCrop=2;legacy.enhanced=true;
 auto current=ns2ui::UiConfig::parse(legacy.line(),9);
 assert(current.topCrop==2&&current.enhanced&&current.waveMotion&&current.line()=="1041211211");
 assert(ns2ui::topCropRows(0,240)==0&&ns2ui::topCropRows(1,240)==4);
 assert(ns2ui::topCropRows(2,240)==12&&ns2ui::topCropRows(3,240)==19);
 assert(ns2ui::topCropRows(2,480)==24&&ns2ui::topCropRows(4,240)==0);
 std::vector<uint32_t> croppedInput(320*240,0xff2188ff),croppedOutput(1280*720);
 std::fill_n(croppedInput.begin(),320*12,0xff000000);
 const auto offset=320*ns2ui::topCropRows(2,240);
 assert(scaler.draw(croppedInput.data()+offset,320,228,croppedOutput.data(),1280,1280,720));
 assert(croppedOutput.front()==0xff2188ff&&croppedOutput.back()==0xff2188ff);
 assert(filter.draw(croppedInput.data()+offset,320,228,croppedOutput.data(),1280,1280,720));
 assert(croppedOutput.front()==0xff2188ff&&croppedOutput.back()==0xff2188ff);
 std::cout<<"Overscan crop bounds, black border removal, and saved 2x settings passed\n";
 std::cout<<"2x Bilinear: 225 pixel-exact size combinations; FPS and settings migration passed\n";
 std::cout<<"Scale plan: 144 pixel-exact size combinations and stride padding passed\n";
}
