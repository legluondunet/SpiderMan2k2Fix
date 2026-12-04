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
using CaptureKey=std::array<int,12>;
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
inline int uv_bin(float v) {
    if(!std::isfinite(v))return 0;
    return int((std::max)(-32.f,(std::min)(32.f,v))*1024.f);
}
inline CaptureKey capture_key(const Quad& q,const Bounds& b,bool mapped,int texture=0) {
    return {capture_bin(b.l),capture_bin(b.t),capture_bin(b.r),capture_bin(b.b),
            protected_projection_candidate(q)?1:0,mapped?1:0,
            capture_bin(q[0].z*100000.f),texture,
            uv_bin(q[0].u),uv_bin(q[0].v),uv_bin(q[3].u),uv_bin(q[3].v)};
}
// Diagnostic categories, NOT ownership or rendering rules. Separate
// quotas prevent animated glyphs and projected world effects from
// exhausting the budget before other visible HUD elements appear.
enum class CaptureFamily {projected,large,atlas_candidate,small};
inline CaptureFamily capture_family(const Quad& q,const Bounds& b,int w,int h) {
    if(protected_projection_candidate(q))return CaptureFamily::projected;
    if(b.r-b.l>.35f*w||b.b-b.t>.35f*h)return CaptureFamily::large;
    float ul=q[0].u,ur=ul,vt=q[0].v,vb=vt;
    for(const auto& v:q) {
        if(!std::isfinite(v.u)||!std::isfinite(v.v))return CaptureFamily::small;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    if(b.r-b.l<=.2f*w&&b.b-b.t<=.2f*h&&
       ur-ul>0.f&&ur-ul<=.25f&&vb-vt>0.f&&vb-vt<=.25f)
        return CaptureFamily::atlas_candidate;
    return CaptureFamily::small;
}
inline const char* family_name(CaptureFamily f) {
    switch(f) {
        case CaptureFamily::projected:return "projected";
        case CaptureFamily::large:return "large";
        case CaptureFamily::atlas_candidate:return "atlas_candidate";
        default:return "small";
    }
}
struct CaptureBuckets {
    CaptureSet<16> projected,large;
    CaptureSet<40> atlas;
    CaptureSet<24> small;
    void reset(){projected.reset();large.reset();atlas.reset();small.reset();}
    std::size_t size()const{return projected.size()+large.size()+atlas.size()+small.size();}
    bool insert(CaptureFamily f,const CaptureKey& k){
        switch(f) {
            case CaptureFamily::projected:return projected.insert(k);
            case CaptureFamily::large:return large.insert(k);
            case CaptureFamily::atlas_candidate:return atlas.insert(k);
            default:return small.insert(k);
        }
    }
};
// Numeric capture-local texture tokens. No raw pointer values are logged.
class TextureTokens {
    std::array<std::uintptr_t,64> ids_{};
    std::size_t used_=0;
public:
    void reset(){used_=0;}
    int token(std::uintptr_t id) {
        if(!id)return 0;
        for(std::size_t i=0;i<used_;++i)if(ids_[i]==id)return int(i+1);
        if(used_==ids_.size())return -1;
        ids_[used_++]=id;return int(used_);
    }
};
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
// Pause-only trial, based on the 2026-12-04 correlated screenshots and
// capture 3. The backdrop must precede the observed glyph sequence.
// These are deliberately conservative render signatures, not engine state.
enum class PausePart {none,backdrop,title,entry,selected,selector};
inline bool pause_depth(const Quad& q,float z,float rhw) {
    for(const auto& v:q)
        if(!std::isfinite(v.z)||!std::isfinite(v.rhw)||
           std::fabs(v.z-z)>0.00000015f||std::fabs(v.rhw-rhw)>150.f)return false;
    return true;
}
inline PausePart pause_part(const Quad& q,int w,int h) {
    Bounds b{};
    if(w<640||h<480||w>1920||h>1200||!bounds(q,b))return PausePart::none;
    const auto close=[](float a,float v,float eps){return std::fabs(a-v)<=eps;};
    if(pause_depth(q,.000665833f,665833.f)&&
       close(b.l,0,1)&&close(b.t,0,1)&&close(b.r,float(w),1)&&close(b.b,float(h),1)&&
       close(q[0].u,.015625f,.001f)&&close(q[0].v,.015625f,.001f)&&
       close(q[3].u,.984375f,.001f)&&close(q[3].v,.984375f,.001f))
        return PausePart::backdrop;
    if(b.l<.20f*w||b.r>.80f*w||b.t<.25f*h||b.b>.80f*h)return PausePart::none;
    if(pause_depth(q,.000415833f,415833.f)&&
       close((b.r-b.l)/w,.04f,.001f)&&close((b.b-b.t)/h,.01f,.001f)&&
       close(q[0].u,.0078125f,.001f)&&close(q[0].v,.0078125f,.001f)&&
       close(q[3].u,.9921875f,.001f)&&close(q[3].v,.9921875f,.001f))
        return PausePart::selector;
    if(capture_family(q,b,w,h)!=CaptureFamily::atlas_candidate)return PausePart::none;
    const float hh=(b.b-b.t)/h;
    const float vh=std::fabs(q[3].v-q[0].v);
    if(pause_depth(q,.000581667f,581667.f)&&close(hh,49.28f/1080,.002f)&&
       close(vh,.0605469f,.002f)&&b.t<.40f*h)return PausePart::title;
    if(pause_depth(q,.000498333f,498333.f)&&close(vh,.0605469f,.002f)) {
        if(close(hh,26.88f/1080,.002f))return PausePart::entry;
        if(close(hh,40.123f/1080,.003f))return PausePart::selected;
    }
    return PausePart::none;
}
inline float pause_scale(PausePart part) {
    switch(part) {
        case PausePart::title:return 1.25f;
        case PausePart::entry:return 1.35f;
        case PausePart::selected:case PausePart::selector:return 1.15f;
        default:return 1.f;
    }
}
class PauseSequence {
    bool active_=false;
public:
    void reset(){active_=false;}
    PausePart observe(PausePart part) {
        if(part==PausePart::backdrop){active_=true;return PausePart::none;}
        if(part==PausePart::none){reset();return part;}
        return active_?part:PausePart::none;
    }
};
// Apply a common horizontal line-center transform (including glyph
// advances) and the shared glyph-row vertical midpoint. Original engine
// row heights already follow the viewport. No fixed output pixel sizes.
inline bool enlarge_pause(Quad& q,PausePart part,int w,int h) {
    const float scale=pause_scale(part);
    Bounds b{};
    if(scale==1.f||w<640||h<480||w>1920||h>1200||!bounds(q,b))return false;
    const auto canvas=graphics::fit_4_3(w,h);
    const float cx=canvas.x+canvas.w*.5f,cy=(b.t+b.b)*.5f;
    Quad out=q;
    for(auto& v:out) {
        v.x=cx+(v.x-cx)*scale;
        v.y=cy+(v.y-cy)*scale;
        if(v.x<canvas.x||v.x>canvas.x+canvas.w||
           v.y<canvas.y||v.y>canvas.y+canvas.h)return false;
    }
    q=out;return true;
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
