#pragma once
#include "graphics_settings.h"
#include <array>
#include <cmath>

namespace ui_quad {
struct Vertex {float x,y,z,rhw;std::uint32_t diffuse;float u,v;};
static_assert(sizeof(Vertex)==28,"D3D8 XYZRHW diffuse TEX1 layout");
using Quad=std::array<Vertex,4>;
struct Bounds {float l,t,r,b;};
inline bool bounds(const Quad& q,Bounds& b) {
    b={q[0].x,q[0].y,q[0].x,q[0].y};
    for(const auto& v:q) {
        if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||
           !std::isfinite(v.rhw)||v.rhw<=0||v.z<0||v.z>1)return false;
        b.l=(std::min)(b.l,v.x);b.r=(std::max)(b.r,v.x);
        b.t=(std::min)(b.t,v.y);b.b=(std::max)(b.b,v.y);
    }
    return b.r>b.l&&b.b>b.t;
}
// Candidate experiment only; ownership of this draw path must be
// confirmed by visual A/B testing. Preserve full-frame effects and
// edge-attached horizontal cinematic bands.
inline bool map(const Quad& in,Quad& out,int w,int h) {
    if(w<4||h<3||w>2048||h>2048)return false;
    const auto canvas=graphics::fit_4_3(w,h);
    if(canvas.w==w&&canvas.h==h)return false;
    Bounds b{};
    if(!bounds(in,b))return false;
    if(b.l < -float(w)||b.r > 2.f*w||b.t < -float(h)||b.b > 2.f*h)return false;
    const bool across=b.l<=.02f*w&&b.r>=.98f*w;
    if(across&&((b.t<=.02f*h&&b.b>=.98f*h)||
                (b.t<=.02f*h&&b.b<=.25f*h)||
                (b.t>=.75f*h&&b.b>=.98f*h)))return false;
    out=in;
    for(auto& v:out) {
        v.x=canvas.x+v.x*(float(canvas.w)/w);
        v.y=canvas.y+v.y*(float(canvas.h)/h);
    }
    return true;
}
}
