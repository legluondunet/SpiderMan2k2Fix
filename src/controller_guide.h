#pragma once
#include "video_information_render.h"
#include <cstdint>
namespace controller_guide {
// Presentation only. Never use vendor identity to choose action mappings.
enum class Family { xbox,playstation };
inline constexpr Family family(std::uint16_t vendor) noexcept {
    return vendor==0x054c?Family::playstation:Family::xbox;
}
inline constexpr const char* name(Family f) noexcept {
    return f==Family::playstation?"playstation":"xbox";
}
struct Row {std::string_view action,ps,xbox;};
inline constexpr std::array<Row,13> rows{{
    {"MOVE","LEFT STICK","LEFT STICK"},
    {"CAMERA","RIGHT STICK","RIGHT STICK"},
    {"JUMP","CROSS","A"},
    {"KICK","CIRCLE","B"},
    {"PUNCH","SQUARE","X"},
    {"WEB ATTACK","TRIANGLE","Y"},
    {"CAMERA LOCK","L1","LB"},
    {"WEB MODIFIER","L2","LT"},
    {"WEB ZIP","R1","RB"},
    {"WEB SWING","R2","RT"},
    {"CRAWL","L3","L3"},
    {"AIM CAMERA","R3","R3"},
    {"PAUSE","START","START"}
}};
inline constexpr std::string_view control(const Row& r,Family f) noexcept {
    return f==Family::playstation?r.ps:r.xbox;
}
// Native-atlas reference layout. Keep the two columns in the original
// central canvas, with the original title and footer outside it.
inline std::vector<ui_quad::Quad> page(Family f,int w,int h,const ui_quad::Vertex& original) {
    std::vector<ui_quad::Quad> out;
    if(w<640||h<480||w>2048||h>2048)return out;
    const auto canvas=graphics::fit_4_3(w,h);
    const float scale=.00066f*canvas.h;
    using namespace video_information_render;
    constexpr std::array<unsigned,7> left_rows{{0,1,2,4,3,5,12}};
    constexpr std::array<unsigned,6> right_rows{{6,7,8,9,10,11}};
    const auto column=[&](const auto& indices,float l,float r) {
        for(auto i:indices) {
            const auto& row=rows[i];
            if(text_width(row.action,scale)+text_width(control(row,f),scale)>.92f*(r-l))
                return false;
        }
        for(unsigned j=0;j<indices.size();++j) {
            const auto& row=rows[indices[j]];
            const float y=canvas.y+(.245f+.079f*j)*canvas.h;
            text(out,row.action,l,y,scale,original);
            const auto label=control(row,f);
            text(out,label,r-text_width(label,scale),y,scale,original);
        }
        return true;
    };
    out.reserve(256);
    if(!column(left_rows,canvas.x+.065f*canvas.w,canvas.x+.46f*canvas.w)||
       !column(right_rows,canvas.x+.54f*canvas.w,canvas.x+.935f*canvas.w))return {};
    return out;
}
inline constexpr std::string_view footer(Family f) noexcept {
    return f==Family::playstation?"PLAYSTATION CONTROLLER":"XBOX CONTROLLER";
}
// Captured Controller Setup (build 162, F7 id 5). Keyboard Setup
// shares the two mattes but not the bottom controller-type arrows.
// Reset all evidence at each Present. Require successful same-device
// matte and arrow submissions before replacing any native glyph.
inline unsigned matte(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    using video_information_render::close_to;
    if(w<640||h<480||!ui_quad::combat_depth(q,.0003325f,332500.f))return 0;
    for(const auto& v:q)if(v.diffuse!=0xff000000u||v.u!=.5f||v.v!=.5f)return 0;
    if(!close_to(b.l,-.15f*w,3)||!close_to(b.r,1.15f*w,3))return 0;
    if(close_to(b.t,-.22f*h,3)&&close_to(b.b,.18f*h,3))return 1;
    if(close_to(b.t,.82f*h,3)&&close_to(b.b,1.22f*h,3))return 2;
    return 0;
}
inline unsigned selector_arrow(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    using video_information_render::close_to;
    if(w<640||h<480||!ui_quad::combat_depth(q,.000249167f,249167.f)||
        !close_to(b.t,.848f*h,3)||!close_to(b.b,.912f*h,3)||
        !close_to(b.r-b.l,.05f*w,3))return 0;
    const bool left=b.l>=.045f*w&&b.l<=.15f*w;
    const bool right=b.l>=.53f*w&&b.l<=.61f*w;
    if(left==right)return 0;
    for(const auto& v:q)
        if(v.diffuse!=0xffffffffu||
           !(close_to(v.u,1.f/128,.0001f)||close_to(v.u,127.f/128,.0001f))||
           !(close_to(v.v,1.f/256,.0001f)||close_to(v.v,255.f/256,.0001f)))return 0;
    if(!close_to(q[0].u,left?127.f/128:1.f/128,.0001f))return 0;
    return left?1:2;
}
inline bool glyph_span(const ui_quad::Quad& q,float span) noexcept {
    if(!ui_quad::combat_depth(q,.000248333f,248333.f))return false;
    float min_u=1,max_u=0,min_v=1,max_v=0;
    for(const auto& v:q) {
        if((v.diffuse&0xffffffu)!=0xffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        min_u=(std::min)(min_u,v.u);max_u=(std::max)(max_u,v.u);
        min_v=(std::min)(min_v,v.v);max_v=(std::max)(max_v,v.v);
    }
    return max_u>min_u&&max_u-min_u<.11f&&
        video_information_render::close_to(max_v-min_v,span,.0006f);
}
inline bool footer_glyph(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    return b.l>=.15f*w&&b.r<=.56f*w&&b.t>=.84f*h&&b.b<=.90f*h&&
        b.b-b.t>=.012f*h&&b.b-b.t<=.035f*h&&glyph_span(q,41.f/512);
}
inline bool setup_body_glyph(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(b.l<.035f*w||b.r>.965f*w||b.t<.20f*h||b.b>.78f*h||
       b.b-b.t<.012f*h||b.b-b.t>.04f*h)return false;
    if(glyph_span(q,34.f/512)||glyph_span(q,41.f/512))return true;
    // The setup rows are fixed on six native baselines (11 actions).
    // Permit alternate highlighted glyphs / font cells only in those
    // old label and value columns, never the title, footer or artwork.
    const float y=(b.t+b.b)*.5f/h;
    bool row=false;
    for(unsigned i=0;i<6;++i)
        if(std::fabs(y-(.244075f+.088f*i))<.012f)row=true;
    if(!row||b.r-b.l>.06f*w)return false;
    const float x=(b.l+b.r)*.5f/w;
    if(!((x>=.035f&&x<=.20f)||(x>=.24f&&x<=.36f)||
         (x>=.47f&&x<=.66f)||(x>=.78f&&x<=.93f)))return false;
    float min_u=1,max_u=0,min_v=1,max_v=0;
    for(const auto& v:q) {
        if(!std::isfinite(v.z)||!std::isfinite(v.rhw)||
           v.z<.000240f||v.z>.000260f||std::fabs(v.rhw-v.z*1.e9f)>1000.f||
           !std::isfinite(v.u)||!std::isfinite(v.v)||v.u<0||v.u>1||v.v<0||v.v>1)return false;
        min_u=(std::min)(min_u,v.u);max_u=(std::max)(max_u,v.u);
        min_v=(std::min)(min_v,v.v);max_v=(std::max)(max_v,v.v);
    }
    const float du=max_u-min_u,dv=max_v-min_v;
    return du>0&&du<.13f&&dv>=.035f&&dv<=.11f;
}
struct Evidence {
    unsigned mattes=0,arrows=0;
    bool drawn=false;
    void reset() noexcept {*this={};}
    bool ready() const noexcept {return mattes==3&&arrows==3;}
};
inline std::vector<ui_quad::Quad> footer_page(Family f,int w,int h,const ui_quad::Vertex& original,bool centered=false) {
    std::vector<ui_quad::Quad> out;
    if(w<640||h<480||w>2048||h>2048)return out;
    const auto canvas=graphics::fit_4_3(w,h);
    const auto label=footer(f);
    const float scale=centered?.00078f*canvas.h:.00052f*h;
    using namespace video_information_render;
    // Native arrows are asymmetric, centered around x=.35 of original
    // screen space before the existing 4:3 map.
    const float center=canvas.x+(centered?.5f:.35f)*canvas.w;
    text(out,label,center-text_width(label,scale)*.5f,.87f*h,scale,original);
    return out;
}
}
