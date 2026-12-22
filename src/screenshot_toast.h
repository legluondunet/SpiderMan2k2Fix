#pragma once
#include "video_information_render.h"
#include <cstdint>
#include <string_view>

namespace screenshot_toast {
enum class Result {none,saved,failed};
inline constexpr std::uint64_t duration_ms=2000;
inline std::string_view message(Result result) noexcept {
    return result==Result::saved?"SCREENSHOT SAVED":
           result==Result::failed?"SCREENSHOT FAILED":"";
}
struct Notice {
    Result result=Result::none;
    std::uint64_t started=0;
    void publish(Result r,std::uint64_t now) noexcept {result=r;started=now;}
    void clear() noexcept {result=Result::none;}
    Result visible(std::uint64_t now,bool focused) noexcept {
        if(!focused||now<started||now-started>=duration_ms)clear();
        return result;
    }
};
struct Layout {int left=0,top=0,right=0,bottom=0,border=0,padding=0;float scale=0;};
inline Layout layout(int width,int height,Result result) noexcept {
    if(width<320||height<240||result==Result::none)return {};
    const float scale=.00066f*height;
    const int padding=(std::max)(4,int(10.f*height/1080.f+.5f));
    const int border=(std::max)(1,int(2.f*height/1080.f+.5f));
    const int bottom=height-(std::max)(4,int(.018f*height+.5f));
    const int panel_height=int(std::ceil(42.f*scale))+2*padding+2*border;
    const int panel_width=int(std::ceil(video_information_render::text_width(message(result),scale)+scale))+
                          2*padding+border;
    if(panel_width>width||panel_height>bottom)return {};
    return {0,bottom-panel_height,panel_width,bottom,border,padding,scale};
}
inline constexpr std::uint32_t background=0xff000000u,outline=0xffac1018u;
inline ui_quad::Quad rectangle(float l,float t,float r,float b,std::uint32_t color) noexcept {
    return {{{l,t,0,1,color,0,0},{r,t,0,1,color,0,0},
             {l,b,0,1,color,0,0},{r,b,0,1,color,0,0}}};
}
// Identify differently sized native uppercase cells, rather than a generic
// 512x512 texture. Match all four corners, allowing a one-pixel UV inset.
inline unsigned glyph_bit(const ui_quad::Quad& q) noexcept {
    using namespace video_information_render;
    for(char ch='A';ch<='Z';++ch) {
        const auto g=glyph(ch);
        const float u=g.x/512.f,v=g.y/512.f;
        const float r=(g.x+g.w)/512.f,b=(g.y+41)/512.f;
        const auto at=[](float x,float a,float tolerance) {return std::fabs(x-a)<=tolerance;};
        if(at(q[0].u,u,.0001f)&&at(q[0].v,v,.0001f)&&
           at(q[1].u,r,1.01f/512)&&at(q[1].v,v,.0001f)&&
           at(q[2].u,u,.0001f)&&at(q[2].v,b,1.01f/512)&&
           at(q[3].u,q[1].u,.0001f)&&at(q[3].v,q[2].v,.0001f))
            return 1u<<(ch-'A');
    }
    return 0;
}
inline bool distinct_glyphs(unsigned mask) noexcept {return mask&&(mask&(mask-1));}
}
