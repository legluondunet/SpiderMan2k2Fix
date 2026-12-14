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
// Observed automatic capture anchors. These identify draw families,
// not semantic ownership of a legal screen or dialog font.
inline unsigned frontend_capture_anchor(const Quad& q,const Bounds& b,int w,int h) {
    if(w<640||h<480||w>1920||h>1200||3*w<=4*h||9*w>16*h)return 0;
    const auto close=[](float a,float b){return std::fabs(a-b)<=3.f;};
    auto depth=[&](float z,float rhw){
        for(const auto& v:q)if(std::fabs(v.z-z)>.0000001f||std::fabs(v.rhw-rhw)>100.f)return false;
        return true;
    };
    if(close(b.l,0)&&close(b.t,0)&&close(b.r,.2f*w)&&close(b.b,(8.f/15.f)*h)) {
        if(depth(.0000999149f,999167.f))return 1;
        if(depth(.0000582481f,582500.f))return 2;
    }
    if(depth(.0003325f,332500.f)&&close(b.l,-.15f*w)&&close(b.r,1.15f*w)&&
       ((close(b.t,-.05f*h)&&close(b.b,.55f*h))||
        (close(b.t,.55f*h)&&close(b.b,1.15f*h))))return 3;
    return 0;
}
// Build 79 F7 identifies a distinct button atlas family in the combat
// panel. Capture-local texture numbers are NOT persistent identifiers.
// Restrict the experiment to the five observed circular atlas cells and
// the observed WC cell, with their native depth, size and row geometry.
// Never rescale letter glyphs.
inline bool combat_depth(const Quad& q,float z,float rhw) {
    for(const auto& v:q)
        if(std::fabs(v.z-z)>0.0000001f||std::fabs(v.rhw-rhw)>100.f)return false;
    return true;
}
inline bool combat_panel(const Quad& q,const Bounds& b,int w,int h) {
    if(w<640||h<480||!combat_depth(q,.0003325f,332500.f))return false;
    for(const auto& v:q)
        if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)return false;
    return std::fabs(b.l-.05f*w)<2.f&&std::fabs(b.r-.95f*w)<2.f&&
           std::fabs(b.t-.05f*h)<2.f&&std::fabs(b.b-.95f*h)<2.f;
}
inline bool combat_pause_backdrop(const Quad& q,const Bounds& b,int w,int h) {
    return combat_depth(q,.000665833f,665833.f)&&
           std::fabs(b.l)<2.f&&std::fabs(b.t)<2.f&&
           std::fabs(b.r-w)<2.f&&std::fabs(b.b-h)<2.f;
}
inline bool combat_button_width_candidate(const Quad& in,const Bounds& b,int w,int h) {
    if(w<640||h<480||w>1920||h>1200||3*w<=4*h||9*w>16*h||
       !combat_depth(in,.000248333f,248333.f))return false;
    // The button renderer already uses approximately equal physical X/Y
    // dimensions. Its atlas includes transparent padding, so preserve
    // the original rectangle aspect (not a forced square rectangle).
    if(std::fabs((b.b-b.t)-.033f*h)>.75f)return false;
    const float row=(b.t/h-.184f)/.045f;
    if(row<-.03f||row>13.03f||std::fabs(row-std::round(row))>.03f)return false;
    const float x=b.l/w;
    if(!((x>=.079f&&x<=.16f)||(x>=.499f&&x<=.58f)))return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if(!std::isfinite(v.u)||!std::isfinite(v.v))return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const auto close=[](float a,float b){return std::fabs(a-b)<.00015f;};
    if(!close(vt,.03125f)||!close(vb,.578125f))return false;
    const float width=b.r-b.l;
    // Build 81 F7: WC is a separate square native cell, only at the
    // beginning of the combo. Restore its aspect without moving the center.
    if(close(ul,.44140625f)&&close(ur,.509765625f))
        return std::fabs(width-.033f*h)<=.75f&&
            (std::fabs(b.l-.08f*w)<2.f||std::fabs(b.l-.5f*w)<2.f);
    if(std::fabs(width-.03025f*h)>.75f||!close(ur-ul,.0625f))return false;
    for(const float cell:{.001953125f,.15234375f,.224609375f,.296875f,.369140625f})
        if(close(ul,cell))return true;
    return false;
}
inline bool restore_combat_button_width(const Quad& in,Quad& mapped,const Bounds& b,int w,int h) {
    if(!combat_button_width_candidate(in,b,w,h))return false;
    Bounds out{};if(!bounds(mapped,out))return false;
    const auto canvas=graphics::fit_4_3(w,h);
    const float desired=(b.r-b.l)*float(canvas.h)/h;
    const float current=out.r-out.l;
    if(current<=0||desired<=current||desired/current>1.334f)return false;
    const float cx=(out.l+out.r)*.5f;
    for(auto& v:mapped)v.x=cx+(v.x-cx)*(desired/current);
    return true;
}
// Build 80: preserving icon width alone leaves almost zero inter-button
// clearance. Keep the 4:3 column anchor, but expand the advance of the
// small glyphs within the native combo strip, including punctuation.
// This is an opt-in combat-panel trial, not a global font spacing rule.
inline bool combat_layout_size(int w,int h) noexcept {
    return w>=640&&h>=480&&w<=1920&&h<=1200&&3*w>4*h&&9*w<=16*h;
}
inline bool combat_uniform_gray(const Quad& q) noexcept {
    const auto c=q[0].diffuse;
    // 0x4c/4d: original dim branch; 0x66: revised dim branch;
    // 0x8c: previous trial; 0xaf: native available branch.
    if(c!=0xff4c4c4cu&&c!=0xff4d4d4du&&c!=0xff666666u&&
       c!=0xff8c8c8cu&&c!=0xffafafafu)return false;
    for(const auto& v:q)if(v.diffuse!=c)return false;
    return true;
}
inline bool combat_sequence_column(const Quad& in,const Bounds& b,int w,int h,float& anchor) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000248333f,248333.f))return false;
    const float row=std::round((b.t/h-.184f)/.045f);
    if(row<0||row>13)return false;
    const float top=(.184f+.045f*row)*h;
    if(b.t<top-.012f*h||b.b>top+.045f*h||b.r<=b.l||b.b<=b.t||
       b.r-b.l>.041f*h||b.b-b.t>.045f*h)return false;
    for(const auto& v:in)
        if(!std::isfinite(v.u)||!std::isfinite(v.v)||v.u<0||v.u>1||v.v<0||v.v>1)return false;
    for(const float origin:{.08f*w,.5f*w}) {
        if(b.l>=origin-2.f&&b.r<=origin+.145f*h) {
            anchor=origin;return true;
        }
    }
    return false;
}
inline bool spread_combat_sequence(const Quad& in,Quad& mapped,const Bounds& b,int w,int h) {
    float anchor=0;
    if(!combat_sequence_column(in,b,w,h,anchor)||!combat_uniform_gray(in))return false;
    const auto c=graphics::fit_4_3(w,h);
    const float sx=float(c.w)/w,sy=float(c.h)/h;
    // Measured native button pitch = 43.68/1080 of screen height.
    // Target pitch = .0425 of the effective canvas height (45.9 at 1080p).
    const float stretch=(.0425f*sy)/((43.68f/1080.f)*sx);
    if(stretch<=1.f||stretch>1.41f)return false;
    const float delta=((b.l+b.r)*.5f-(anchor+.015125f*h))*sx*(stretch-1.f);
    if(!std::isfinite(delta)||std::fabs(delta)>.045f*h)return false;
    for(auto& v:mapped)v.x+=delta;
    return true;
}
inline bool combat_attack_label(const Quad& in,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000248333f,248333.f))return false;
    if(std::fabs((b.b-b.t)-(40.8f/1080.f)*h)>1.f||b.r-b.l>.05f*h)return false;
    const float y=b.t/h-(.184f-6.719f/1080.f);
    const float row=std::round(y/.045f);
    if(row<0||row>13||std::fabs(y-.045f*row)>.0015f)return false;
    return (b.l>=.2f*w-1.f&&b.r<=.46f*w)||(b.l>=.62f*w-1.f&&b.r<=.88f*w);
}
inline bool brighten_combat_available(const Quad& in,Quad& mapped,const Bounds& b,int w,int h) {
    // Match only the measured native unlocked tint, never infer unlock
    // state from row position or change the native gameplay state.
    if(in[0].diffuse!=0xffafafafu||!combat_uniform_gray(in))return false;
    float anchor=0;
    if(!combat_sequence_column(in,b,w,h,anchor)&&!combat_attack_label(in,b,w,h))return false;
    for(auto& v:mapped)v.diffuse=0xffe6e6e6u;
    return true;
}
// Build 90: the native frontend text quads already have physical
// glyph proportions; the canvas map compresses them a second time.
// Keep a single center anchor for the entire measured text region,
// not each glyph independently (which would corrupt spacing).
enum class FrontendWidth {none,frame,glyph};
inline FrontendWidth restore_frontend_width(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h))return FrontendWidth::none;
    const auto c=graphics::fit_4_3(w,h);
    const float cx=.5f*w;
    const auto close=[&](float a,float target){return std::fabs(a-target)<=3.f;};
    const auto half_width_ok=[&](float x){return x>=.18f*h&&x<=.24f*h;};
    const auto half_height_ok=[&](float y){return y>=.075f*h&&y<=.11f*h;};
    const float halfw=(b.r-b.l)*.5f,halfh=(b.b-b.t)*.5f;
    const bool centered_x=close((b.l+b.r)*.5f,cx);
    const bool centered_y=close((b.t+b.b)*.5f,.5f*h);
    bool frame=false;
    float native_halfw=halfw;
    // The font trial changes native measurement. Match a bounded centered
    // frame family rather than the old exact pixel dimensions; keep its
    // 392/1080 reference width while allowing native height to follow text.
    if(combat_depth(in,.000249167f,249167.f)) {
        frame=centered_x&&centered_y&&half_width_ok(halfw)&&half_height_ok(halfh);
        for(const auto& v:in)if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)frame=false;
    } else if(combat_depth(in,.000246675f,246675.f)) {
        const bool horizontal=centered_x&&half_width_ok(halfw)&&b.b-b.t<=3.f&&
            half_height_ok(std::fabs((b.t+b.b)*.5f-.5f*h));
        const bool vertical=centered_y&&half_height_ok(halfh)&&b.r-b.l<=3.f&&
            half_width_ok((std::max)(std::fabs(b.l-cx),std::fabs(b.r-cx)));
        if(vertical)native_halfw=(std::max)(std::fabs(b.l-cx),std::fabs(b.r-cx));
        frame=horizontal||vertical;
        for(const auto& v:in)if(v.diffuse!=0xffb2b2b2u)frame=false;
    }
    if(frame) {
        const float k=(196.f/1080.f)*h/native_halfw;
        const float mapped_center=c.x+.5f*c.w;
        for(std::size_t i=0;i<out.size();++i)out[i].x=mapped_center+(in[i].x-cx)*k;
        return FrontendWidth::frame;
    }
    // Only the two measured native white glyph layers in the central
    // frontend text area. Check atlas cell size and physical aspect,
    // exclude large artwork, selection glow, matte and projected quads.
    if(!combat_depth(in,.000165f,165000.f)&&!combat_depth(in,.0000816667f,81666.8f))
        return FrontendWidth::none;
    if(b.l<.30f*w||b.r>.70f*w||b.t<.30f*h||b.b>.72f*h||
       b.b-b.t<.012f*h||b.b-b.t>.065f*h||b.r-b.l>.06f*h)return FrontendWidth::none;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if(v.diffuse!=0xffffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return FrontendWidth::none;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.008f||du>.10f||std::fabs(dv-.06640625f)>.001f)return FrontendWidth::none;
    const float ratio=((b.r-b.l)/(b.b-b.t))/(du/dv);
    if(!std::isfinite(ratio)||ratio<.90f||ratio>1.15f)return FrontendWidth::none;
    const float mapped_center=c.x+.5f*c.w;
    for(std::size_t i=0;i<out.size();++i)out[i].x=mapped_center+(in[i].x-cx);
    return FrontendWidth::glyph;
}
// New Game F7: a separate uppercase atlas has a 0.080078125 UV
// row height, not the accepted dialog's 0.06640625. Correct whole
// text-run advances around a shared anchor; never stretch each cell
// separately. 1.4 is a reference-based visual trial, not a native
// engine scale. Keep the existing exit rules independent.
// Build 94: the main carousel has its own native text/trail fitting.
// Recognize the observed circle draw within the current tiled menu pass.
// A new menu background starts a new pass; never retain the circle across
// a subsequent submenu background. This is a draw-context guard, not a
// definitive engine screen-state hook.
class FrontendCarouselContext {
    bool seen_=false,submenu_=false;
    unsigned compact_mattes_=0;
public:
    void reset(){seen_=false;submenu_=false;compact_mattes_=0;}
    bool seen()const{return seen_;}
    bool compact_submenu()const{return compact_mattes_==3&&!seen_;}
    bool legacy_submenu()const{return submenu_&&!seen_;}
    bool submenu()const{return (submenu_||compact_mattes_==3)&&!seen_;}
    void observe(const Quad& q,const Bounds& b,int w,int h) {
        if(!combat_layout_size(w,h)){reset();return;}
        const auto close=[](float a,float target){return std::fabs(a-target)<=3.f;};
        if((combat_depth(q,.000831667f,831667.f)||combat_depth(q,.000915f,915000.f))&&
           close(b.l,0)&&close(b.t,0)&&close(b.r,.2f*w)&&close(b.b,(8.f/15.f)*h))
            reset();
        // Stable upper/lower submenu matte, independently observed in
        // Options, Difficulty and Specials. The carousel's moving
        // translucent text shares depth with the alternate menu entries.
        // Require this opaque, fully open panel before accepting them.
        if(combat_depth(q,.0003325f,332500.f)&&
           close(b.l,-.15f*w)&&close(b.r,1.15f*w)&&
           ((close(b.t,-.4f*h)&&close(b.b,.2f*h))||
            (close(b.t,.8f*h)&&close(b.b,1.4f*h)))) {
            bool opaque=true;
            for(const auto& v:q)
                if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)opaque=false;
            if(opaque)submenu_=true;
        }
        // Controller/Keyboard Setup and the returned Control Options
        // use the shorter 18%/82% matte pair. Both opaque panels must
        // be observed on this frame; a single panel is not a menu.
        if(combat_depth(q,.0003325f,332500.f)&&
           close(b.l,-.15f*w)&&close(b.r,1.15f*w)) {
            bool opaque=true;
            for(const auto& v:q)
                if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)opaque=false;
            if(opaque) {
                if(close(b.t,-.22f*h)&&close(b.b,.18f*h))compact_mattes_|=1;
                if(close(b.t,.82f*h)&&close(b.b,1.22f*h))compact_mattes_|=2;
            }
        }
        if(!combat_depth(q,.000749167f,749167.f)||
           !close((b.l+b.r)*.5f,.7f*w)||!close((b.t+b.b)*.5f,.5f*h)||
           b.r-b.l<.24f*w||b.r-b.l>.401f*w||
           b.b-b.t<.32f*h||b.b-b.t>.535f*h||
           std::fabs((b.r-b.l)/w/( (b.b-b.t)/h )-.75f)>.005f)return;
        for(const auto& v:q)
            if(v.diffuse!=0xffffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
               (std::fabs(v.u-.001953125f)>.0001f&&std::fabs(v.u-.998046875f)>.0001f)||
               (std::fabs(v.v-.001953125f)>.0001f&&std::fabs(v.v-.998046875f)>.0001f))return;
        seen_=true;
    }
};
// Startup notice: separate small white font, measured independently
// at 1920x1080 and 1920x1200. Keep native line centers and advance;
// the large tiled logo artwork is never a candidate.
inline bool enlarge_startup_notice_text(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.0000915815f,915833.f))return false;
    const float gh=b.b-b.t,gw=b.r-b.l;
    if(gh<.012f*h||gh>.026f*h||gw<=0||gw>.035f*h||
       b.l<.15f*w||b.r>.85f*w||b.t<.15f*h||b.b>.85f*h)return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if(v.diffuse!=0xffffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.009f||du>.10f||std::fabs(dv-.0546875f)>.0005f)return false;
    const float ratio=(gw/gh)/(du/dv);
    if(!std::isfinite(ratio)||ratio<.85f||ratio>1.20f)return false;
    const auto c=graphics::fit_4_3(w,h);
    const float cx=.5f*w,cy=(b.t+b.b)*.5f,ox=c.x+.5f*c.w;
    constexpr float scale=1.4f;
    // Do not alter any line whose transformed glyph escapes the
    // central notice region; the observed text is well inside it.
    if(ox+(b.l-cx)*scale< c.x+.04f*c.w||
       ox+(b.r-cx)*scale> c.x+.96f*c.w)return false;
    for(std::size_t i=0;i<out.size();++i) {
        out[i].x=ox+(in[i].x-cx)*scale;
        out[i].y=cy+(in[i].y-cy)*scale;
    }
    return true;
}
// Gameplay F7 (Dec 4) and build 97 periodic samples: the objective
// text has its own near-depth and 31/512 atlas row. Restore physical
// glyph proportions and the whole run advance, then scale 1.4 as
// indicated by the maintainer's classic/auto comparison. This is a
// narrow objective-row trial, not a global HUD or font multiplier.
inline bool enlarge_gameplay_objective(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000998333f,998333.f))return false;
    const float gh=b.b-b.t,gw=b.r-b.l;
    if(std::fabs(b.t/h-735.248f/1080.f)>.006f||
       gh<.022f*h||gh>.032f*h||gw<=0||gw>.04f*h||
       b.l<.10f*w||b.r>.90f*w)return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        // Preserve the original alpha, including objective fade-in/out.
        if((v.diffuse&0x00ffffffu)!=0x00ffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.012f||du>.10f||std::fabs(dv-.060546875f)>.0005f)return false;
    const float ratio=(gw/gh)/(du/dv);
    if(!std::isfinite(ratio)||ratio<.90f||ratio>1.15f)return false;
    const auto c=graphics::fit_4_3(w,h);
    const float cx=.5f*w,cy=(b.t+b.b)*.5f,ox=c.x+.5f*c.w;
    constexpr float scale=1.4f;
    for(std::size_t i=0;i<out.size();++i) {
        out[i].x=ox+(in[i].x-cx)*scale;
        out[i].y=cy+(in[i].y-cy)*scale;
    }
    return true;
}
// Identify the two-part height-meter artwork for one automatic
// gameplay capture. This anchor never changes the meter geometry.
inline bool gameplay_capture_anchor(const Quad& q,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(q,.000998333f,998333.f))return false;
    const auto close=[](float a,float target){return std::fabs(a-target)<=3.f;};
    if(!close(b.l,.809375f*w)||!close(b.r,.909375f*w)||
       !close(b.t,.50625f*h)||!close(b.b,(.50625f+4.f/15.f)*h))return false;
    for(const auto& v:q)
        if(!std::isfinite(v.u)||!std::isfinite(v.v)||
           (std::fabs(v.u-.0078125f)>.0002f&&std::fabs(v.u-.9921875f)>.0002f)||
           (std::fabs(v.v-.00390625f)>.0002f&&std::fabs(v.v-.99609375f)>.0002f))return false;
    return true;
}
// The native carousel draws its opaque label and translucent animation
// trail at separate depths (build 94 F7 capture). Both must share one
// affine transform: scaling only the foreground leaves a second word.
// Preserve the native alpha, relative positions, sizes and glyph advances.
inline bool enlarge_carousel_label(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h))return false;
    const bool foreground=combat_depth(in,.000331667f,331667.f);
    const bool trail=combat_depth(in,.000248333f,248333.f);
    if(!foreground&&!trail)return false;
    const float gh=b.b-b.t,gw=b.r-b.l;
    if(gh<.008f*h||gh>.10f*h||gw<=0||gw>.12f*h||
       b.l<.51f*w||b.r>.97f*w||b.t<.28f*h||b.b>.72f*h)return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if((v.diffuse&0xffffffu)!=0xffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.009f||du>.10f||std::fabs(dv-.080078125f)>.0006f)return false;
    const float ratio=(gw/gh)/(du/dv);
    if(!std::isfinite(ratio)||ratio<.85f||ratio>1.20f)return false;
    // Fixed shared scale and anchor; no per-glyph height cap, which
    // would distort the relative size of the two animation layers.
    constexpr float scale=1.8f;
    const auto c=graphics::fit_4_3(w,h);
    const float anchor=.7f*w,ox=c.x+.7f*c.w,cy=.48f*h;
    for(std::size_t i=0;i<out.size();++i) {
        out[i].x=ox+(in[i].x-anchor)*scale;
        out[i].y=cy+(in[i].y-cy)*scale;
    }
    return true;
}
enum class FrontendMenuText {none,title,entry};
inline FrontendMenuText enlarge_frontend_menu_text(const Quad& in,Quad& out,const Bounds& b,int w,int h,bool carousel=false,bool stable_submenu=false) {
    if(carousel)return !stable_submenu&&enlarge_carousel_label(in,out,b,w,h)?FrontendMenuText::entry:FrontendMenuText::none;
    if(!combat_layout_size(w,h))return FrontendMenuText::none;
    const bool title=combat_depth(in,.0000816667f,81666.8f)&&
        b.l>=.045f*w&&b.r<=.95f*w&&b.t>=.045f*h&&b.b<=.18f*h&&
        b.b-b.t>=.036f*h&&b.b-b.t<=.056f*h;
    const bool normal_layer=combat_depth(in,.000331667f,331667.f);
    const bool alternate_layer=stable_submenu&&combat_depth(in,.000248333f,248333.f)&&
        b.l>=.25f*w&&b.r<=.75f*w;
    const bool entry=(normal_layer||alternate_layer)&&
        b.l>=.15f*w&&b.r<=.85f*w&&b.t>=.24f*h&&b.b<=.81f*h&&
        b.b-b.t>=.019f*h&&b.b-b.t<=.052f*h&&
        (b.b-b.t<=.025f*w||
         // Measured large Development Credits line, excluded by the old
         // carousel size guard. Allow only the centered stable row.
         (stable_submenu&&b.l>=.25f*w&&b.r<=.75f*w&&
          std::fabs((b.t+b.b)*.5f/h-.5405f)<.025f&&b.b-b.t<=.048f*h));
    if((!title&&!entry)||b.r-b.l<=0||b.r-b.l>.075f*h)return FrontendMenuText::none;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        // Stable submenu trails share the foreground's transform. Keep
        // their original alpha and native animation offset; do not
        // enlarge the main carousel or other translucent artwork.
        if((v.diffuse!=0xffffffffu&&
            !(entry&&alternate_layer&&(v.diffuse&0x00ffffffu)==0x00ffffffu))||
           !std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return FrontendMenuText::none;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.012f||du>.10f||std::fabs(dv-.080078125f)>.0006f)return FrontendMenuText::none;
    const float ratio=((b.r-b.l)/(b.b-b.t))/(du/dv);
    if(!std::isfinite(ratio)||ratio<.90f||ratio>1.15f)return FrontendMenuText::none;
    const auto c=graphics::fit_4_3(w,h);
    const float anchor=title?.1f*w:.5f*w;
    const float mapped_anchor=c.x+anchor*float(c.w)/w;
    const float y=title?b.t:(b.t+b.b)*.5f;
    constexpr float size=1.4f;
    for(std::size_t i=0;i<out.size();++i) {
        out[i].x=mapped_anchor+(in[i].x-anchor)*size;
        out[i].y=y+(in[i].y-y)*size;
    }
    return title?FrontendMenuText::title:FrontendMenuText::entry;
}
// The mixed-case text uses a different atlas row from the uppercase
// menu labels. Check actual glyph geometry, never large artwork.
inline bool detail_glyph(const Quad& in,const Bounds& b,float row,bool allow_fade=false) {
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if((allow_fade?(v.diffuse&0xffffffu)!=0xffffffu:v.diffuse!=0xffffffffu)||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.009f||du>.10f||std::fabs(dv-row)>.0005f||b.b<=b.t)return false;
    const float ratio=((b.r-b.l)/(b.b-b.t))/(du/dv);
    return std::isfinite(ratio)&&ratio>=.85f&&ratio<=1.20f;
}
inline void scale_text_run(const Quad& in,Quad& out,const Bounds& b,int w,int h,
                           float anchor,float scale) {
    const auto c=graphics::fit_4_3(w,h);
    const float ox=c.x+anchor*float(c.w)/w,cy=(b.t+b.b)*.5f;
    for(std::size_t i=0;i<out.size();++i) {
        out[i].x=ox+(in[i].x-anchor)*scale;
        out[i].y=cy+(in[i].y-cy)*scale;
    }
}
// The two lower Control Options labels cross the generic submenu's
// .25*w glyph cutoff. Identify their own pair of arrows first.
inline unsigned control_options_arrow(const Quad& q,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(q,.000249167f,249167.f))return 0;
    const auto near_value=[](float a,float c){return std::fabs(a-c)<=2.f;};
    if(!near_value(b.t,.668f*h)||!near_value(b.b,.732f*h)||
       !near_value(b.r-b.l,.05f*w))return 0;
    const bool left=near_value(b.l,.625f*w),right=near_value(b.l,.925f*w);
    if(left==right)return 0;
    for(const auto& v:q)if((v.diffuse&0xffffffu)!=0xffffffu||
       !(std::fabs(v.u-1.f/128)<.0001f||std::fabs(v.u-127.f/128)<.0001f)||
       !(std::fabs(v.v-1.f/256)<.0001f||std::fabs(v.v-255.f/256)<.0001f))return 0;
    if(std::fabs(q[0].u-(left?127.f/128:1.f/128))>.0001f)return 0;
    return left?1u:2u;
}
inline bool enlarge_control_options_label(const Quad& in,Quad& out,const Bounds& b,int w,int h,
                                          unsigned arrows,bool non_carousel) {
    if(arrows!=3||!non_carousel||!combat_layout_size(w,h)||
       !combat_depth(in,.000248333f,248333.f)||
       b.l<.20f*w||b.r>.40f*w||b.r-b.l>.035f*w||
       std::fabs(b.b-b.t-29.4f*w/1920.f)>1.f)return false;
    const float top=b.t+22.499f*w/1920.f;
    if(std::fabs(top-.60f*h)>2.f&&std::fabs(top-.70f*h)>2.f)return false;
    if(!detail_glyph(in,b,.080078125f,true))return false;
    scale_text_run(in,out,b,w,h,.30f*w,1.4f);
    return true;
}
// Control Options has an exact title available before the body is
// drawn. Do not wait for the matte animation to reach its final extent.
// Keep native focus scaling and alpha, and use each row's own anchor.
inline bool enlarge_control_options_entry(const Quad& in,Quad& out,const Bounds& b,int w,int h,
                                          bool current_controls) {
    if(!current_controls||!combat_layout_size(w,h)||
       (!combat_depth(in,.000248333f,248333.f)&&!combat_depth(in,.000331667f,331667.f))||
       b.b-b.t<.018f*h||b.b-b.t>.065f*h||b.r-b.l<=0||b.r-b.l>.06f*w||
       !detail_glyph(in,b,.080078125f,true))return false;
    const float y=(b.t+b.b)*.5f/h;
    float anchor=0;
    if((std::fabs(y-.293f)<.035f||std::fabs(y-.393f)<.035f)&&
       b.l>=.28f*w&&b.r<=.72f*w)anchor=.5f*w;
    else if(std::fabs(y-.493f)<.035f) {
        if(b.l>=.15f*w&&b.r<=.45f*w)anchor=.30f*w;
        else if(b.l>=.73f*w&&b.r<=.87f*w)anchor=.80f*w;
    }
    if(anchor==0)return false;
    scale_text_run(in,out,b,w,h,anchor,1.4f);
    return true;
}
// Compact Control Options: its vibration row has moved from y=.60 to
// y=.50. Scale the complete native label and value about their own column
// centers; the generic centered-entry rule splits this off-center run.
inline bool enlarge_compact_vibration(const Quad& in,Quad& out,const Bounds& b,int w,int h,
                                      bool compact_controls) {
    if(!compact_controls||!combat_layout_size(w,h)||
       !combat_depth(in,.000248333f,248333.f))return false;
    const float cy=(b.t+b.b)*.5f;
    if(std::fabs(cy-.493f*h)>.018f*h||
       b.b-b.t<.018f*h||b.b-b.t>.052f*h||
       b.r-b.l<=0||b.r-b.l>.045f*w||
       !detail_glyph(in,b,.080078125f,true))return false;
    const bool label=b.l>=.15f*w&&b.r<=.45f*w;
    const bool value=b.l>=.73f*w&&b.r<=.87f*w;
    if(!label&&!value)return false;
    scale_text_run(in,out,b,w,h,(label?.30f:.80f)*w,1.4f);
    return true;
}
// Loading F7: Please Wait and central hints share the 28/512 atlas
// row but occupy separate depths. Preserve line centers and logo.
// The native font experiment changes glyph dimensions before the
// rendering hook. Recover reference cell dimensions for recognition
// only; never use these bounds to change a submitted vertex.
inline Bounds native_font_reference_bounds(const Bounds& b,int w,int h) noexcept {
    if(w<=0||h<=0)return b;
    const float cx=(b.l+b.r)*.5f,cy=(b.t+b.b)*.5f;
    const float hw=(b.r-b.l)*.5f*1024.f/w,hh=(b.b-b.t)*.5f*768.f/h;
    return {cx-hw,cy-hh,cx+hw,cy+hh};
}
inline bool native_font_loading_candidate(const Quad& q,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||b.l<0||b.r>w)return false;
    const auto ref=native_font_reference_bounds(b,w,h);
    // Original 1080p captures: 20.52--29.16 pixel cells. Native
    // reference sizes are fixed pixels, not a fraction of the display.
    if(ref.b-ref.t<20.5f||ref.b-ref.t>29.2f||
       ref.r-ref.l<=0||ref.r-ref.l>43.2f)return false;
    const float cy=(b.t+b.b)*.5f/h;
    const bool wait=combat_depth(q,.0000665815f,665833.f)&&
        cy>=.82f&&cy<=.88f&&ref.l>=.35f*w&&ref.r<=.65f*w;
    const bool tip=combat_depth(q,.0000499148f,499167.f)&&cy>=.43f&&cy<=.58f;
    return (wait||tip)&&detail_glyph(q,ref,.0546875f);
}
inline bool enlarge_loading_text(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||b.b-b.t<.019f*h||b.b-b.t>.027f*h||
       b.r-b.l<=0||b.r-b.l>.04f*h||b.l<0||b.r>w)return false;
    const bool wait=combat_depth(in,.0000665815f,665833.f)&&
        b.t>=.82f*h&&b.b<=.88f*h&&b.l>=.35f*w&&b.r<=.65f*w;
    const bool tip=combat_depth(in,.0000499148f,499167.f)&&
        b.t>=.43f*h&&b.b<=.58f*h;
    if((!wait&&!tip)||!detail_glyph(in,b,.0546875f))return false;
    scale_text_run(in,out,b,w,h,.5f*w,1.4f);
    return true;
}
enum class FrontendDetailText {none,prompt,statistic};
inline FrontendDetailText enlarge_frontend_detail(const Quad& in,Quad& out,const Bounds& b,int w,int h,bool stable_submenu) {
    if(!stable_submenu||!combat_layout_size(w,h)||b.b-b.t<.019f*h||
       b.b-b.t>.027f*h||b.r-b.l<=0||b.r-b.l>.04f*h||
       !detail_glyph(in,b,.06640625f))return FrontendDetailText::none;
    const bool prompt=combat_depth(in,.000248333f,248333.f)&&
        b.t>=.32f*h&&b.b<=.36f*h&&b.l>=.40f*w&&b.r<=.60f*w;
    if(prompt) {
        scale_text_run(in,out,b,w,h,.5f*w,1.4f);
        return FrontendDetailText::prompt;
    }
    // Five measured statistics rows, left and right aligned. Keep
    // both column anchors and the original row centers; use a smaller
    // 1.25 trial scale because the lines are only 23.8px apart.
    if(!combat_depth(in,.000331667f,331667.f))return FrontendDetailText::none;
    const float row=(b.t*1080.f/h-495.196f)/23.8f;
    if(row<-.15f||row>4.15f||std::fabs(row-std::round(row))>.15f)return FrontendDetailText::none;
    const bool left=b.l>=.249f*w&&b.r<=.40f*w;
    const bool right=b.l>=.65f*w&&b.r<=.752f*w;
    if(!left&&!right)return FrontendDetailText::none;
    scale_text_run(in,out,b,w,h,(left?.25f:.75f)*w,1.25f);
    return FrontendDetailText::statistic;
}
// Build 101, native 1920x1200 pause confirmation. This frame is
// larger than the accepted frontend Exit frame. Match only its measured
// centered geometry and native outline layer, not arbitrary game borders.
inline bool pause_confirmation_vertical(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000246675f,246675.f))return false;
    const auto close=[](float a,float target){return std::fabs(a-target)<=2.f;};
    if(!close(b.r-b.l,2.f)||!close(b.t,.5f*h-.1120667f*h)||
       !close(b.b,.5f*h+.1120667f*h))return false;
    const bool left=close(b.l,.5f*w-.25395f*h);
    const bool right=close(b.r,.5f*w+.25395f*h);
    if(left==right)return false;
    for(const auto& v:in)
        if(v.diffuse!=0xffb2b2b2u||(v.u!=0.f&&v.u!=1.f)||(v.v!=0.f&&v.v!=1.f))return false;
    Bounds mapped{};
    if(!bounds(out,mapped))return false;
    // Keep a full two-pixel physical border and move its outer edge
    // outward onto whole pixels. A small overlap preserves the corner.
    // The screenshot shows the left edge missing despite its draw call;
    // this is a bounded rasterization trial, not a proven depth fix.
    const float l=left?std::ceil(mapped.l)-2.f:std::floor(mapped.r);
    for(auto& v:out)v.x=l+(v.x-mapped.l)*2.f/(mapped.r-mapped.l);
    return true;
}
// Build 102 dedicated modal capture: the four explanatory rows have
// 26.88px native cells and 32.04px row advance at 1920x1200. Keep
// their vertical centers and restore native horizontal advance.
// Only the measured modal foreground, never the underlying pause labels.
inline bool pause_confirmation_panel(const Quad& q,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(q,.000249167f,249167.f))return false;
    const auto close=[](float a,float target){return std::fabs(a-target)<=2.f;};
    if(!close(b.l,.5f*w-.25395f*h)||!close(b.r,.5f*w+.25395f*h)||
       !close(b.t,.3879333f*h)||!close(b.b,.6120667f*h))return false;
    for(const auto& v:q)if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)return false;
    return true;
}
inline bool enlarge_pause_confirmation_text(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000165f,165000.f))return false;
    const float gh=b.b-b.t,gw=b.r-b.l;
    if(std::fabs(gh-.0224f*h)>.6f||gw<=0||gw>.035f*h||
       b.l<.5f*w-.18f*h||b.r>.5f*w+.18f*h)return false;
    const float row=(b.t*1200.f/h-490.191f)/32.04f;
    if(row<-.04f||row>3.04f||std::fabs(row-std::round(row))>.04f)return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if(v.diffuse!=0xffafafafu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.009f||du>.10f||std::fabs(dv-.060546875f)>.0005f)return false;
    const float ratio=(gw/gh)/(du/dv);
    if(!std::isfinite(ratio)||ratio<.90f||ratio>1.15f)return false;
    // 1.12 * 26.88 = 30.1056, less than the 32.04 row advance.
    // The full observed widest line also fits the mapped panel at
    // both supported aspect ratios, with a bounded common scale.
    const auto canvas=graphics::fit_4_3(w,h);
    // Reserve .00895*h of the native panel half-width (.25395*h)
    // before mapping to the canvas. A full .18*h text envelope
    // remains inside that inner edge even at 16:9.
    const float scale=(std::min)(1.12f,.245f*float(canvas.w)/w/.18f);
    scale_text_run(in,out,b,w,h,.5f*w,scale);
    return true;
}
// Build 108 F7 modal controls: same atlas as the message, but a separate
// foreground layer and two lower rows. Retain the native focus pulse.
inline bool enlarge_pause_confirmation_buttons(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.0000816667f,81666.8f))return false;
    const float gh=b.b-b.t,gw=b.r-b.l,cy=(b.t+b.b)*.5f/h;
    if(gh<.022f*h||gh>.040f*h||gw<=0||gw>.035f*h||
       b.l<.5f*w-.08f*h||b.r>.5f*w+.08f*h)return false;
    if(!((cy>=.535f&&cy<=.544f)||(cy>=.571f&&cy<=.580f)))return false;
    float ul=in[0].u,ur=ul,vt=in[0].v,vb=vt;
    for(const auto& v:in) {
        if(v.diffuse!=0xffafafafu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const float du=ur-ul,dv=vb-vt;
    if(du<.009f||du>.10f||std::fabs(dv-.060546875f)>.0005f)return false;
    const float ratio=(gw/gh)/(du/dv);
    if(!std::isfinite(ratio)||ratio<.90f||ratio>1.15f)return false;
    // A modest common scale avoids changing the selected/unselected
    // animation ratio; both rows keep their native vertical centers.
    scale_text_run(in,out,b,w,h,.5f*w,1.08f);
    return true;
}
inline bool pause_confirmation_atlas(const Quad& in,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||b.l<.5f*w-.255f*h||b.r>.5f*w+.255f*h||
       b.t<.385f*h||b.b>.615f*h)return false;
    // Foreground of the measured black panel. Capture only, never
    // infer the actual font size or modify an unidentified glyph.
    for(const auto& v:in)if(v.z>=.000249167f||v.z<=0.f)return false;
    return capture_family(in,b,w,h)==CaptureFamily::atlas_candidate;
}
// Reserve a separate diagnostic quota for the lower modal region.
// This is a geometric capture filter, not an assertion of button ownership.
inline bool pause_confirmation_lower_atlas(const Quad& in,const Bounds& b,int w,int h) {
    return pause_confirmation_atlas(in,b,w,h)&&b.t>=.515f*h&&b.b<=.615f*h;
}
// The original exit matte seam is at 55% of screen height. Translate
// its two thin horizontal outlines by 5% of height, preserving their
// animated offset, native thickness, length and tint. The vertical
// outlines, panels and all unrelated menu lines are left untouched.
// Exact black matte halves of the native Exit dialog. Unlike the
// carousel predicate these stay present when the modal owns the UI.
inline unsigned exit_dialog_panel(const Quad& q,const Bounds& b,int w,int h) {
    if(w<640||h<480||!combat_depth(q,.0003325f,332500.f))return 0;
    for(const auto& v:q)
        if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)return 0;
    if(std::fabs(b.l+.15f*w)>3.f||std::fabs(b.r-1.15f*w)>3.f)return 0;
    if(std::fabs(b.t+.05f*h)<3.f&&std::fabs(b.b-.55f*h)<3.f)return 1;
    if(std::fabs(b.t-.55f*h)<3.f&&std::fabs(b.b-1.15f*h)<3.f)return 2;
    return 0;
}
// Observed pair of full-width cinematic mattes in the US 1.3 trace.
 // Diagnostic geometry only: does not prove a skippable script.
inline unsigned cinematic_band(const Quad& q,const Bounds& b,int w,int h) {
    if(w<640||h<480||!combat_depth(q,.000165833f,165833.f))return 0;
    if(std::fabs(b.l)>3.f||std::fabs(b.r-w)>3.f)return 0;
    constexpr float fraction=225.f/1080.f;
    if(std::fabs(b.t)<3.f&&std::fabs(b.b-h*fraction)<3.f)return 1;
    if(std::fabs(b.t-h*(1.f-fraction))<3.f&&std::fabs(b.b-h)<3.f)return 2;
    return 0;
}
inline bool center_exit_seam(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||!combat_depth(in,.000329175f,329175.f))return false;
    if(std::fabs(b.l+.15f*w)>3.f||std::fabs(b.r-1.15f*w)>3.f||
       b.b-b.t>3.f||std::fabs((b.t+b.b)*.5f-.55f*h)>.018f*h)return false;
    for(const auto& v:in)if(v.diffuse!=0xffb2b2b2u)return false;
    for(auto& v:out)v.y-=.05f*h;
    return true;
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
