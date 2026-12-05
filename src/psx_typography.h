// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <ft2build.h>
#include FT_FREETYPE_H
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ns2ui {
inline uint32_t nextCodepoint(std::string_view text,std::size_t& at){
 constexpr uint32_t bad=0xfffd;
 const uint8_t first=text[at++];
 if(first<0x80)return first>=32&&first!=127?first:' ';
 const int n=first>=0xc2&&first<=0xdf?1:first>=0xe0&&first<=0xef?2:first>=0xf0&&first<=0xf4?3:0;
 if(n==0||at+static_cast<std::size_t>(n)>text.size())return bad;
 uint32_t cp=first&static_cast<uint8_t>(0x7f>>(n+1));
 for(int i=0;i<n;++i){
   const uint8_t next=text[at+i];
   if((next&0xc0)!=0x80)return bad;
   cp=(cp<<6)|(next&0x3f);
 }
 at+=n;
 if((n==2&&cp<0x800)||(n==3&&cp<0x10000)||(cp>=0xd800&&cp<=0xdfff)||cp>0x10ffff)return bad;
 return cp;
}

inline constexpr FT_Int32 fontFlags=FT_LOAD_NO_BITMAP|FT_LOAD_TARGET_NORMAL;
struct TypesetGlyph {FT_UInt glyph;int x;};
struct Typeset {
 std::array<TypesetGlyph,256> entries{};
 std::size_t count=0;
 int width=0;
 bool clipped=false;
};

inline FT_UInt glyphIndex(FT_Face face,uint32_t cp){
 const auto index=FT_Get_Char_Index(face,cp);
 return index?index:FT_Get_Char_Index(face,'?');
}
inline FT_Pos kern(FT_Face face,FT_UInt prior,FT_UInt index){
 FT_Vector offset{};
 if(prior&&FT_HAS_KERNING(face))FT_Get_Kerning(face,prior,index,FT_KERNING_DEFAULT,&offset);
 return offset.x;
}
inline Typeset typeset(FT_Face face,int pixelSize,std::string_view content,int limit){
 Typeset run;
 if(!face||pixelSize<=0||limit<=0||FT_Set_Pixel_Sizes(face,0,pixelSize))return run;
 FT_UInt prior=0;
 FT_Pos x=0;
 const FT_Pos right=static_cast<FT_Pos>(limit)*64;
 for(std::size_t at=0;at<content.size();){
   if(run.count==run.entries.size()){run.clipped=true;break;}
   const auto index=glyphIndex(face,nextCodepoint(content,at));
   if(FT_Load_Glyph(face,index,fontFlags))continue;
   const auto pen=x+kern(face,prior,index);
   const auto end=pen+face->glyph->advance.x;
   if(end>right){run.clipped=true;break;}
   run.entries[run.count++]={index,static_cast<int>(pen>>6)};
   x=end;prior=index;
 }
 if(run.clipped){
   const auto ellipsis=glyphIndex(face,0x2026);
   if(!FT_Load_Glyph(face,ellipsis,fontFlags)){
     const auto size=face->glyph->advance.x;
     while(run.count&&(x+size>right||run.count==run.entries.size())){
       x=static_cast<FT_Pos>(run.entries[--run.count].x)*64;
     }
     if(x+size<=right){run.entries[run.count++]={ellipsis,static_cast<int>(x>>6)};x+=size;}
   }
 }
 run.width=static_cast<int>(x>>6);
 return run;
}
}
