// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cmath>

namespace ns2ui::padmark {
inline constexpr int x=32,y=17,w=75,h=48;
// Coordinates in the controller's local space. The narrow bridge and swept
// grips are drawn as a single silhouette, not as the old generic button tile.
inline float capsule(float x,float y,float a,float b,float c,float d,float r){
 const float dx=c-a,dy=d-b;
 const float t=std::clamp(((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy),0.f,1.f);
 const float u=x-a-t*dx,v=y-b-t*dy;
 return std::sqrt(u*u+v*v)-r;
}
inline float circle(float x,float y,float a,float b,float r){
 const float u=x-a,v=y-b;
 return std::sqrt(u*u+v*v)-r;
}
inline float box(float x,float y,float a,float b,float hw,float hh,float r){
 const float u=std::abs(x-a)-hw+r,v=std::abs(y-b)-hh+r;
 const float U=std::max(u,0.f),V=std::max(v,0.f);
 return std::sqrt(U*U+V*V)+std::min(std::max(u,v),0.f)-r;
}
inline float shell(float x,float y){
 return std::min({box(x,y,37.5f,19.f,22.f,11.f,6.f),
   capsule(x,y,19.f,18.f,10.5f,35.f,8.5f),
   capsule(x,y,56.f,18.f,64.5f,35.f,8.5f)});
}
inline unsigned coverage(float distance,float scale){
 return static_cast<unsigned>(255.f*std::clamp(0.5f-distance*scale,0.f,1.f)+0.5f);
}
}
