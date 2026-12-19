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
       w<4||h<3||unsigned(w)>graphics::max_render_width||unsigned(h)>graphics::max_render_height)return false;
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
    if(w<640||h<480||!graphics::standard_canvas(unsigned(w),unsigned(h))||3*w<=4*h)return 0;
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
inline bool combat_layout_size(int w,int h) noexcept {
    return w>=640&&h>=480&&graphics::standard_canvas(unsigned(w),unsigned(h));
}
// Functional rendering and recognition must not depend on whether
// the aspect map moves vertices. Exact 4:3 uses the unchanged quad.
inline bool identity_layout(int w,int h) noexcept {
    return combat_layout_size(w,h)&&3*w==4*h;
}
// Level-end BONUS screen: exact successful F7 capture, 1920x1080.
// Require both distinct black mattes, the overscanned backdrop and
// the leading B glyph, all in one successfully presented frame.
// Do not identify it from generic black rectangles or a score glyph.
inline unsigned bonus_evidence(const Quad& q,const Bounds& b,int w,int h) noexcept {
    if(!combat_layout_size(w,h))return 0;
    const auto close=[](float a,float t){return std::fabs(a-t)<=3.f;};
    const auto color=[&](std::uint32_t c){
        for(const auto& v:q)if(v.diffuse!=c)return false;
        return true;
    };
    if(color(0xff000000u)&&combat_depth(q,.000415833f,415833.f)&&
       close(b.l,-.15f*w)&&close(b.r,1.15f*w)) {
        for(const auto& v:q)if(v.u!=.5f||v.v!=.5f)return 0;
        if(close(b.t,-.4f*h)&&close(b.b,.2f*h))return 1;
        if(close(b.t,.8f*h)&&close(b.b,1.4f*h))return 2;
    }
    if(color(0xff000000u)&&combat_depth(q,.000915833f,915833.f)&&
       close(b.l,0)&&close(b.t,0)&&close(b.r,1.2f*w)&&close(b.b,1.2f*h)&&
       q[0].u==.015625f&&q[0].v==.015625f&&q[3].u==.984375f&&q[3].v==.984375f)return 4;
    if(color(0xffafafafu)&&combat_depth(q,.000248333f,248333.f)&&
       close(b.l,.08f*w)&&close(b.t,126.856f*h/1080.f)&&
       close(b.r,215.944f*w/1920.f)&&close(b.b,205.606f*h/1080.f)&&
       q[0].u==114.f/512&&q[0].v==38.f/512&&
       q[3].u==132.f/512&&q[3].v==69.f/512)return 8;
    return 0;
}
inline bool bonus_frame_ready(unsigned evidence) noexcept {return (evidence&15u)==15u;}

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
// Build 101, native 1920x1200 pause confirmation. This frame is
// larger than the accepted frontend Exit frame. Match only its measured
// centered geometry and native outline layer, not arbitrary game borders.
inline bool pause_confirmation_vertical(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||3*w==4*h||!combat_depth(in,.000246675f,246675.f))return false;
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
// Identify the centered solid-outline Exit panel, not its oversized
// backdrop or horizontal seam. The original 4K capture gives the
// normalized side positions; the 1920x1200 screenshot has the same panel.
inline unsigned frontend_exit_border_side(const Quad& in,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||3*w<=4*h||
       !combat_depth(in,.000246675f,246675.f))return 0;
    const auto close=[](float a,float target){return std::fabs(a-target)<=2.f;};
    if(std::fabs(b.r-b.l-2.f)>.05f||
       !close(b.t,.41612f*h)||!close(b.b,.58388f*h))return 0;
    for(const auto& v:in)
        if(v.diffuse!=0xffb2b2b2u||(v.u!=0.f&&v.u!=1.f)||(v.v!=0.f&&v.v!=1.f))return 0;
    const float cx=(b.l+b.r)*.5f;
    if(close(cx,.3638671875f*w))return 1;
    if(close(cx,.6361328125f*w))return 2;
    return 0;
}
// Duplicate only the already submitted, aligned LEFT native edge onto
// its symmetric right position. Translate (don't reverse) the vertices
// so the winding, UVs and render state stay identical to the native draw.
inline bool frontend_exit_mirror(const Quad& aligned,unsigned side,int w,Quad& mirror) {
    Bounds b{};
    if(side!=1||w<640||!bounds(aligned,b)||std::fabs(b.r-b.l-2.f)>.05f||
       b.l<0||b.r>=.5f*w)return false;
    const float dx=w-b.r-b.l;
    mirror=aligned;
    for(auto& v:mirror)v.x+=dx;
    return true;
}
// High-resolution frontend border trial. The 4K F7 capture showed
// both native two-pixel vertical outlines compressed to 1.5 pixels.
// Restrict to the observed solid gray frontend outline layers; leave
// horizontal edges, text, textures, gameplay and unrelated small modes alone.
inline bool frontend_vertical_pixel_border(const Quad& in,Quad& out,const Bounds& b,int w,int h) {
    if(!combat_layout_size(w,h)||3*w<=4*h||
       (h<=1200&&!frontend_exit_border_side(in,b,w,h))||
       std::fabs(b.r-b.l-2.f)>.05f||b.b-b.t<.05f*h)return false;
    if(!combat_depth(in,.000246675f,246675.f)&&
       !combat_depth(in,.000329175f,329175.f))return false;
    for(const auto& v:in)
        if(v.diffuse!=0xffb2b2b2u||(v.u!=0.f&&v.u!=1.f)||(v.v!=0.f&&v.v!=1.f))return false;
    Bounds mapped{};
    if(!bounds(out,mapped)||mapped.r-mapped.l>=2.f)return false;
    // Keep the center within half a pixel of its mapped position.
    const float l=std::round((mapped.l+mapped.r)*.5f-1.f);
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
    if(!combat_layout_size(w,h)||3*w==4*h||!combat_depth(in,.000329175f,329175.f))return false;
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
    if(w<4||h<3||unsigned(w)>graphics::max_render_width||unsigned(h)>graphics::max_render_height)return false;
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
