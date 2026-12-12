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
// Native-atlas reference layout, to be used only once the real
// controller setup screen has been independently authenticated.
// Preserve a central 4:3 canvas and reserve the native title/footer.
inline std::vector<ui_quad::Quad> page(Family f,int w,int h,const ui_quad::Vertex& original) {
    std::vector<ui_quad::Quad> out;
    if(w<640||h<480||w>2048||h>2048)return out;
    const auto canvas=graphics::fit_4_3(w,h);
    const float left=canvas.x+.08f*canvas.w,right=canvas.x+.92f*canvas.w;
    const float scale=.00058f*canvas.h;
    using namespace video_information_render;
    for(const auto& row:rows)
        if(text_width(row.action,scale)+text_width(control(row,f),scale)>
            .78f*(right-left))return {};
    out.reserve(256);
    for(unsigned i=0;i<rows.size();++i) {
        const auto& row=rows[i];
        const float y=canvas.y+(.21f+.045f*i)*canvas.h;
        text(out,row.action,left,y,scale,original);
        const auto label=control(row,f);
        text(out,label,right-text_width(label,scale),y,scale,original);
    }
    return out;
}
}
