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
// Build 57 observed a separate z=0 / RHW=20 family, including quads
// projected millions of pixels off-screen. Its ownership is not established.
// Preserve these vertices even when their bounds happen to lie on-screen.
inline bool protected_projection_candidate(const Quad& q) {
    for(const auto& v:q)
        if(v.z==0.f&&std::fabs(v.rhw-20.f)<.001f)return true;
    return false;
}
// Only arm after a stable release while focused. Focus changes and a
// held key must never be treated as a fresh diagnostic toggle.
class ToggleKey {
    bool armed_=false,releasing_=false;
    std::uint64_t released_at_=0;
public:
    bool sample(bool focused,bool down,std::uint64_t now) {
        if(!focused) {armed_=false;releasing_=false;return false;}
        if(!down) {
            if(!releasing_) {releasing_=true;released_at_=now;}
            if(now>=released_at_&&now-released_at_>=120)armed_=true;
            return false;
        }
        releasing_=false;
        const bool fire=armed_;
        armed_=false;
        return fire;
    }
};
// A bounded, user-triggered HUD capture. Distinguish geometry and draw
// families instead of repeatedly sampling the first background tiles.
using CaptureKey=std::array<int,7>;
template<std::size_t N> class CaptureSet {
    std::array<CaptureKey,N> entries_{};
    std::size_t used_=0;
public:
    void reset(){used_=0;}
    std::size_t size()const{return used_;}
    bool insert(const CaptureKey& k){
        if(used_==N)return false;
        for(std::size_t i=0;i<used_;++i)if(entries_[i]==k)return false;
        entries_[used_++]=k;return true;
    }
};
inline int capture_bin(float value) {
    // All coordinates, including off-screen projected candidates, are
    // logged only in bounded bins; never convert an unbounded float to int.
    if(!std::isfinite(value))return 0;
    return int((std::max)(-32768.f,(std::min)(32768.f,value))/4.f);
}
inline CaptureKey capture_key(const Quad& q,const Bounds& b,bool mapped) {
    return {capture_bin(b.l),capture_bin(b.t),capture_bin(b.r),capture_bin(b.b),
            protected_projection_candidate(q)?1:0,mapped?1:0,
            capture_bin(q[0].z*100000.f)};
}
// Normalize the same centered canvas map used for 2D vertices.
inline bool map_anchor(float x,float y,int w,int h,float& ox,float& oy) {
    if(!std::isfinite(x)||!std::isfinite(y)||x<0||x>1||y<0||y>1||
       w<4||h<3||w>2048||h>2048)return false;
    const auto c=graphics::fit_4_3(w,h);
    if(c.w==w&&c.h==h)return false;
    ox=(c.x+x*c.w)/w;oy=(c.y+y*c.h)/h;
    return true;
}
// The menu matte is drawn with oversized solid panels and separate
// thin outline quads. Build 61 Wine capture shows the panels kept native
// while their outlines were remapped, exposing unintended vertical lines.
// Preserve only the observed overscan outline family, not ordinary frames.
inline bool overscan_matte_outline(const Quad& q,const Bounds& b,int w,int h) {
    for(const auto& v:q)
        if(std::fabs(v.z-.000329175f)>.0000001f||
           std::fabs(v.rhw-329175.f)>100.f)return false;
    const auto within_tolerance=[](float a,float target){return std::fabs(a-target)<=3.f;};
    const float l=-.15f*w,r=1.15f*w;
    const bool horizontal=b.b-b.t<=3.f&&within_tolerance(b.l,l)&&within_tolerance(b.r,r)&&
        (within_tolerance(b.b,.2f*h)||within_tolerance(b.t,.8f*h)||within_tolerance(b.t,-.4f*h)||within_tolerance(b.b,1.4f*h));
    const bool vertical=b.r-b.l<=3.f&&(within_tolerance(b.l,l)||within_tolerance(b.r,r))&&
        ((within_tolerance(b.t,-.4f*h)&&within_tolerance(b.b,.2f*h))||
         (within_tolerance(b.t,.8f*h)&&within_tolerance(b.b,1.4f*h)));
    return horizontal||vertical;
}
// Candidate experiment only; ownership of this draw path must be
// confirmed by visual A/B testing. Preserve full-frame effects and
// edge-attached horizontal cinematic bands.
inline bool map(const Quad& in,Quad& out,int w,int h) {
    if(w<4||h<3||w>2048||h>2048)return false;
    const auto canvas=graphics::fit_4_3(w,h);
    if(canvas.w==w&&canvas.h==h)return false;
    Bounds b{};
    if(!bounds(in,b)||protected_projection_candidate(in)||overscan_matte_outline(in,b,w,h))return false;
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
