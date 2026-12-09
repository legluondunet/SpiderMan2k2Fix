#pragma once
#include "ui_quad.h"
namespace loading_frame_evidence {
// Only identify the six observed loading background tiles. This family
// can also occur during startup; it is NOT a semantic load detector.
// The existing final native loading refresh remains the only hold site.
inline unsigned tile(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.0000999149f,999167.f))return 0;
    for(const auto& v:q) {
        if(v.diffuse!=0xffffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           !((v.u>=0.f&&v.u<=.004f)||(v.u>=.996f&&v.u<=1.f))||
           !((v.v>=0.f&&v.v<=.004f)||(v.v>=.996f&&v.v<=1.f)))return 0;
    }
    const auto close_enough=[](float a,float b){return std::fabs(a-b)<=3.f;};
    const float x[]={0.f,.2f*w,.6f*w,float(w)};
    const float y[]={0.f,(8.f/15.f)*h,(16.f/15.f)*h};
    for(unsigned row=0;row<2;++row)
        for(unsigned col=0;col<3;++col)
            if(close_enough(b.l,x[col])&&close_enough(b.r,x[col+1])&&close_enough(b.t,y[row])&&close_enough(b.b,y[row+1]))
                return 1u<<(row*3+col);
    return 0;
}
enum class Kind {none,illustrated,tip};
struct Evidence {
    unsigned tip_glyphs=0,wait_glyphs=0,tiles=0;
    void reset() noexcept {tip_glyphs=wait_glyphs=tiles=0;}
    void add(bool tip,bool wait,unsigned mask) noexcept {
        if(tip&&tip_glyphs<100)++tip_glyphs;
        if(wait&&wait_glyphs<100)++wait_glyphs;
        tiles|=mask&63u;
    }
    Kind kind() const noexcept {
        if(tip_glyphs>=4)return Kind::tip;
        // A recognized native Please Wait run or the entire measured
        // loading artwork is sufficient under the native final-refresh guard.
        if(wait_glyphs>=4||tiles==63u)return Kind::illustrated;
        return Kind::none;
    }
};
}
