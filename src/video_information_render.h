#pragma once
#include "video_information.h"
#include "ui_quad.h"
#include <vector>

namespace video_information_render {
// Cell rectangles read from the original 512x512 CHISELWIDE 36PX.FON.
// No image/font texture is distributed: rendering reuses the native
// game-bound font atlas, only after the observed menu signature matches.
struct Glyph {int x,y,w;};
inline constexpr std::array<Glyph,26> letters{{
    {311,48,30},{345,48,25},{375,48,24},{404,48,27},{436,48,23},{464,48,22},
    {4,94,28},{37,94,29},{71,94,12},{88,94,19},{112,94,27},{144,94,21},
    {170,94,33},{208,94,29},{242,94,31},{278,94,23},{306,94,31},{342,94,25},
    {372,94,20},{397,94,23},{425,94,28},{458,94,29},{4,140,38},{48,140,27},
    {79,140,25},{109,140,24}
}};
inline constexpr std::array<Glyph,10> digits{{
    {350,2,23},{378,2,23},{406,2,23},{434,2,23},{462,2,23},
    {4,48,23},{32,48,23},{60,48,23},{88,48,23},{116,48,23}
}};
inline Glyph glyph(char ch) noexcept {
    if(ch>='A'&&ch<='Z')return letters[ch-'A'];
    if(ch>='0'&&ch<='9')return digits[ch-'0'];
    if(ch=='-')return {293,2,10};
    if(ch==' ')return {1,2,9};
    return {};
}
inline bool close_to(float a,float b,float tolerance=2.f) noexcept {return std::fabs(a-b)<=tolerance;}
inline bool backdrop(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    return ui_quad::combat_layout_size(w,h)&&
        (ui_quad::combat_depth(q,.000915f,915000.f)||ui_quad::combat_depth(q,.000831667f,831667.f))&&
        close_to(b.l,0)&&close_to(b.t,0)&&close_to(b.r,.2f*w)&&close_to(b.b,(8.f/15.f)*h);
}
inline unsigned arrow(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.000249167f,249167.f)||
       !close_to(b.r-b.l,.04f*w)||!close_to(b.b-b.t,.104f*h))return 0;
    const bool left=close_to(b.l,.53f*w),right=close_to(b.l,.83f*w);
    const bool first=close_to(b.t,.188f*h),third=close_to(b.t,.388f*h);
    if(left==right||first==third)return 0;
    for(const auto& v:q)if(v.diffuse!=0xffffffffu||
        !(close_to(v.u,1.f/128,.0001f)||close_to(v.u,127.f/128,.0001f))||
        !(close_to(v.v,1.f/256,.0001f)||close_to(v.v,255.f/256,.0001f)))return 0;
    if(!close_to(q[0].u,left?127.f/128:1.f/128,.0001f))return 0;
    return 1u<<((third?2:0)+(right?1:0));
}
inline bool body_glyph(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.000248333f,248333.f)||
       b.l<.09f*w||b.r>.94f*w||b.t<.20f*h||b.b>.76f*h||
       b.b-b.t<20.f||b.b-b.t>48.f||b.r-b.l>50.f)return false;
    float min_u=1,max_u=0,min_v=1,max_v=0;
    for(const auto& v:q) {
        if((v.diffuse&0xffffffu)!=0xffffffu||!std::isfinite(v.u)||!std::isfinite(v.v)||
           v.u<0||v.u>1||v.v<0||v.v>1)return false;
        min_u=(std::min)(min_u,v.u);max_u=(std::max)(max_u,v.u);
        min_v=(std::min)(min_v,v.v);max_v=(std::max)(max_v,v.v);
    }
    return max_u>min_u&&close_to(max_v-min_v,41.f/512,.0006f);
}
// Six independently observed leading glyphs: DEtail Level, COlor
// Depth and CUstom Setup. Require the exact atlas cells and native
// anchors, not just a generic submenu or an unobserved VM literal.
inline unsigned label_bits(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!body_glyph(q,b,w,h))return 0;
    const auto cell=[&](char ch,float x,float y,float height) {
        const auto g=glyph(ch);
        return close_to(b.l,x)&&close_to(b.t,y)&&close_to(b.b-b.t,height,1.f)&&
            close_to(q[0].u,g.x/512.f,.0001f)&&close_to(q[0].v,g.y/512.f,.0001f)&&
            close_to(q[3].u,(g.x+g.w)/512.f,.0001f)&&close_to(q[3].v,(g.y+41)/512.f,.0001f);
    };
    const float s=w/1920.f;
    if(cell('D',.1f*w,.45f*h-22.499f*s,29.4f*s))return 1;
    if(cell('E',.1f*w+18.9f*s,.45f*h-22.499f*s,29.4f*s))return 2;
    if(cell('C',.1f*w,.35f*h-22.499f*s,29.4f*s))return 4;
    if(cell('O',.1f*w+16.8f*s,.35f*h-22.499f*s,29.4f*s))return 8;
    if(cell('C',.5f*w-89.775f*s,.60f*h-20.249f*s,26.46f*s))return 16;
    if(cell('U',.5f*w-74.655f*s,.60f*h-20.249f*s,26.46f*s))return 32;
    return 0;
}
// The exact native title is present for ~500 ms before the first body
// glyph. Identify the menu on the last successfully presented frame,
// never by a generic submenu or by waiting for its last row.
// The second keyboard page ends in two '?' cells (space and digit).
// The current full title takes precedence over the preceding frame;
// compact matte evidence is a conservative fallback during a reveal.
inline bool control_family_title(std::string_view title) noexcept {
    return title=="CONTROL?OPTIONS"||title=="CONTROLLER?SETUP"||
           title=="KEYBOARD?SETUP"||title=="KEYBOARD?SETUP??";
}
inline bool control_family_guard(std::string_view title,bool previous,bool compact,bool carousel) noexcept {
    if(carousel)return false;
    if(control_family_title(title))return true;
    if(title.empty())return previous||compact;
    constexpr std::array<std::string_view,4> names{
        "CONTROL?OPTIONS","CONTROLLER?SETUP","KEYBOARD?SETUP","KEYBOARD?SETUP??"};
    for(auto name:names)
        if(title.size()<name.size()&&name.substr(0,title.size())==title)
            return previous||compact;
    return false;
}
enum class MenuTitle {none,video,controls};
struct TitleContext {
    MenuTitle previous=MenuTitle::none;
    void reset() noexcept {previous=MenuTitle::none;}
    void present(std::string_view cells,bool stable,bool success) noexcept {
        reset();
        if(!stable||!success)return;
        if(cells=="VIDEO?OPTIONS")previous=MenuTitle::video;
        else if(cells=="CONTROL?OPTIONS")previous=MenuTitle::controls;
    }
    bool video(bool stable)const noexcept {return stable&&previous==MenuTitle::video;}
    bool controls(bool stable)const noexcept {return stable&&previous==MenuTitle::controls;}
};
struct Frame {
    unsigned arrows=0,labels=0;
    int width=0,height=0;
    bool started=false,previous=false,previous_full=false,drawn=false,present_checked=false;
    unsigned deferred=0;
    void reset() noexcept {*this={};}
    bool native_candidate() const noexcept {
        // Four exact arrows plus the two leading glyphs of both
        // native rows. Custom Setup may still be entering the panel.
        return started&&arrows==15&&(labels&15)==15;
    }
    void begin(int w,int h) noexcept {
        const bool same=started&&width==w&&height==h;
        if(!same||!native_candidate()||drawn)deferred=0;
        previous=same&&native_candidate();
        previous_full=previous&&labels==63;
        started=true;width=w;height=h;
        arrows=labels=0;drawn=false;present_checked=false;
    }
    bool defer_native_present() noexcept {
        // Recognize the transition before Custom Setup appears.
        // Keep the last displayed image for at most three candidate
        // frames, and never defer the same backdrop twice.
        if(present_checked)return false;
        present_checked=true;
        if(!native_candidate()||drawn||deferred>=3)return false;
        ++deferred;
        return true;
    }
    void note_arrow(unsigned bit) noexcept {if(started)arrows|=bit;}
    void note_label(unsigned bit) noexcept {if(started)labels|=bit;}
    bool ready()const noexcept{return started&&previous&&arrows==15;}
};
inline float text_width(std::string_view text,float scale) noexcept {
    float w=0;for(char ch:text)w+=glyph(ch).w*scale;return w;
}
inline void text(std::vector<ui_quad::Quad>& out,std::string_view value,float x,float y,
                 float scale,const ui_quad::Vertex& original) {
    const float top=y-21.f*scale,bottom=y+21.f*scale;
    for(char ch:value) {
        auto g=glyph(ch);
        if(!g.w)continue;
        if(ch!=' ') {
            const float right=x+(g.w+1)*scale;
            const float u=g.x/512.f,v=g.y/512.f,u1=(g.x+g.w)/512.f,v1=(g.y+41)/512.f;
            const float z=original.z,rhw=original.rhw;
            out.push_back({{{x,top,z,rhw,0xffffffff,u,v},{right,top,z,rhw,0xffffffff,u1,v},
                            {x,bottom,z,rhw,0xffffffff,u,v1},{right,bottom,z,rhw,0xffffffff,u1,v1}}});
        }
        x+=g.w*scale;
    }
}
// Common two-column renderer for all replacement menus. Page-specific
// geometry is data; atlas metrics, overlap guard and alignment are shared.
struct TextRow {std::string_view label,value;float center_y;};
struct Column {float left,right,scale,occupancy;};
template<class Rows>
inline bool append_rows(std::vector<ui_quad::Quad>& out,const Rows& rows,
                        Column c,const ui_quad::Vertex& original) {
    if(!(c.right>c.left&&c.scale>0&&c.occupancy>0&&c.occupancy<=1))return false;
    for(const auto& row:rows)
        if(text_width(row.label,c.scale)+text_width(row.value,c.scale)>
           (c.right-c.left)*c.occupancy)return false;
    for(const auto& row:rows) {
        text(out,row.label,c.left,row.center_y,c.scale,original);
        text(out,row.value,c.right-text_width(row.value,c.scale),row.center_y,c.scale,original);
    }
    return true;
}
inline void centered_text(std::vector<ui_quad::Quad>& out,std::string_view value,
                          float center,float y,float scale,const ui_quad::Vertex& original) {
    text(out,value,center-text_width(value,scale)*.5f,y,scale,original);
}
// Retain the accepted visual roles; all sizes are fractions of the
// reference canvas height rather than independently scaled glyphs.
namespace menu_style {
inline constexpr float video_body=.00085f;
inline constexpr float controller_body=.00066f;
inline constexpr float controller_footer=.00078f;
inline constexpr float legacy_footer=.00052f;
}
inline std::vector<ui_quad::Quad> page(const video_mode_observation::Sample& sample,int w,int h,
                                     const ui_quad::Vertex& original) {
    std::vector<ui_quad::Quad> out;
    if(!sample.available||sample.surface.width!=unsigned(w)||sample.surface.height!=unsigned(h))return out;
    const auto model=video_information::rows(sample);
    const auto layout=video_information::layout(w,h);
    std::array<TextRow,7> rows{};
    if(model.size()!=rows.size())return {};
    for(unsigned i=0;i<rows.size();++i)
        rows[i]={model[i].label,model[i].value,float(layout.row_y[i])};
    out.reserve(256);
    if(!append_rows(out,rows,{float(layout.left),float(layout.right),menu_style::video_body*h,.88f},original))return {};
    return out;
}
}
