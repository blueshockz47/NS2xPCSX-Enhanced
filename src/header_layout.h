// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
namespace ns2ui {
struct Span { int x,w; constexpr int end() const { return x+w; } };
inline constexpr Span Zl{34,39}, Zr{720,39}, TopRight{780,460}, SearchBar{680,560};
inline constexpr int searchTop=17,searchHeight=49;
inline constexpr int searchTouchId=4096; // Above the maximum library row index.
inline constexpr bool hitSearch(int x,int y){
 return x>=SearchBar.x&&x<SearchBar.end()&&y>=searchTop&&y<searchTop+searchHeight;
}
inline constexpr int exitButtonX=1102, exitPromptTop=612, exitPromptHeight=42;
inline constexpr Span exitPrompt{982,260};
static_assert(exitPrompt.x<exitButtonX && exitPrompt.end()>=exitButtonX+140);
static_assert(exitPromptTop+exitPromptHeight+7<663);
inline constexpr Span category(int i){return {86+158*i,144};}
inline constexpr int headerGap=8;
inline constexpr int rightCellWidth=(TopRight.w-2*headerGap)/3;
inline constexpr Span topRightCell(int i){
 const int x=TopRight.x+i*(rightCellWidth+headerGap);
 return {x,i==2?TopRight.end()-x:rightCellWidth};
}
static_assert(Zl.end()<category(0).x && category(3).end()<Zr.x && Zr.end()<TopRight.x);
static_assert(SearchBar.end()==TopRight.end() && SearchBar.w>TopRight.w && searchTop+searchHeight<74);
static_assert(topRightCell(0).x==TopRight.x && topRightCell(2).end()==TopRight.end());
}
