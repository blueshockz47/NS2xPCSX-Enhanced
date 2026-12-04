// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
namespace ns2ui {
struct DpadOffset { float x=0, y=0; };
class DpadMotion {
    DpadOffset offset_;
    static float axis(float x) { return std::isfinite(x) ? std::clamp(x,-1.f,1.f) : 0.f; }
    static DpadOffset target(bool l,bool r,bool u,bool d,float sx,float sy) {
        if (l||r||u||d) {
            float x=float(int(r)-int(l)), y=float(int(d)-int(u));
            if (x && y) { x*=.7071067812f; y*=.7071067812f; }
            return {x,y};
        }
        const float x=axis(sx), y=-axis(sy), rad=std::hypot(x,y);
        constexpr float dz=.21f;
        if (rad<=dz) return {};
        const float gain=(std::min(rad,1.f)-dz)/((1.f-dz)*rad);
        return {x*gain,y*gain};
    }
public:
    // Normalized stick +Y up, return screen offset +Y down.
    DpadOffset step(bool l,bool r,bool u,bool d,float sx,float sy,double seconds) {
        if (!std::isfinite(seconds)||seconds<=0) return offset_;
        auto t=target(l,r,u,d,sx,sy);
        const bool idle=t.x==0 && t.y==0;
        const float blend=float(-std::expm1(-(idle?14.0:20.0)*std::min(seconds,.25)));
        offset_.x+=(t.x-offset_.x)*blend; offset_.y+=(t.y-offset_.y)*blend;
        if (idle && std::hypot(offset_.x,offset_.y)<.001f) offset_={};
        return offset_;
    }
    void reset() { offset_={}; }
};
}
