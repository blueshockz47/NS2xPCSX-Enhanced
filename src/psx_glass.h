// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
namespace ns2ui {
struct UiPixels {
 int w, h;
 constexpr int x(int v) const { return v*w/1280; }
 constexpr int y(int v) const { return v*h/720; }
 constexpr int font(int v) const { return std::max(1,(v*h+360)/720); }
 constexpr bool standard() const { return w==1280 && h==720; }
};
constexpr UiPixels libraryPixels(int requested,bool docked,bool game,bool rejected=false) {
 if(!docked || game || rejected)return {1280,720};
 if(requested==1)return {2560,1440};
 if(requested==2)return {3840,2160};
 return {1280,720};
}
constexpr int refreshHz(UiPixels p) { return p.h>=2160?15:p.h>=1440?25:60; }
}
