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
struct Scrollbar { int offset, size; };
inline Scrollbar scrollbar(int page,int pages,int track) {
 if(track<=0||pages<=0)return {0,0};
 const int size=std::min(track,std::max(32,track/pages));
 if(pages==1)return {0,size};
 return {(track-size)*std::clamp(page,0,pages-1)/(pages-1),size};
}
}
