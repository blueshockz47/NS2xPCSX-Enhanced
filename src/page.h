// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
namespace ns2ui {
inline int move(int selected,int delta,int count) {
 return std::clamp(selected+delta,0,std::max(0,count-1));
}
inline int pageStart(int selected,int perPage,int count) {
 return move(selected,0,count)/perPage*perPage;
}
inline int rowAt(int selected,bool grid,int count,int x,int y) {
 int offset=-1;
 if(grid&&x>=34&&x<1243&&y>=139&&y<661){
   const int dx=x-34,dy=y-139;
   if(dx%306<291&&dy%174<163)offset=dy/174*4+dx/306;
 } else if(!grid&&x>=35&&x<837&&y>=141&&y<641) {
   const int dy=y-141;if(dy%50<45)offset=dy/50;
 }
 const int size=grid?12:10;
 if(offset<0||offset>=size)return -1;
 const int row=pageStart(selected,size,count)+offset;
 return row<count?row:-1;
}
struct Scrollbar { int offset, size; };
inline Scrollbar scrollbar(int page,int pages,int track) {
 if(track<=0||pages<=0)return {0,0};
 const int size=std::min(track,std::max(32,track/pages));
 if(pages==1)return {0,size};
 return {(track-size)*std::clamp(page,0,pages-1)/(pages-1),size};
}
}
