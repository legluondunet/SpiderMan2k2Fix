#pragma once
#include <array>
#include <string>
#include <string_view>
#include "graphics_settings.h"
#include "video_mode_observation.h"

namespace video_information {
// One source of truth for the existing verified INI requests and the
// planned information page. Do not equate requests with GPU evidence.
struct Setting {const wchar_t* key;const wchar_t* value;const char* label;};
inline constexpr Setting quality_settings[]={
    {L"GAME_DEPTH",L"32","depth"},
    {L"DETAIL_LEVEL",L"2","detail_custom"},
    {L"TEXTURE_MAX_SIZE",L"0","texture_max_size"},
    {L"TEXTURE_DEPTH_16BPP",L"0","texture_depth_16bpp"},
    {L"DYNAMIC_LIGHTING_ON",L"3","dynamic_lighting"},
    {L"ENVMAP_ON",L"1","environment_mapping"},
    {L"SHADOW_DETAIL",L"2","shadow_detail"}
};
enum class Source {unavailable,measured_backbuffer,requested_quality};
struct Row {std::string_view label;std::string value;Source source;};
using Rows=std::array<Row,7>;
inline Rows rows(const video_mode_observation::Sample& s) {
    const bool valid=s.available&&s.surface.width&&s.surface.height;
    const auto bits=valid?video_mode_observation::storage_bits(s.surface.format):0u;
    return {{
        {"SCREEN RESOLUTION",valid?std::to_string(s.surface.width)+" X "+std::to_string(s.surface.height):"UNAVAILABLE",
            valid?Source::measured_backbuffer:Source::unavailable},
        {"COLOR DEPTH",bits?std::to_string(bits)+" BIT":"UNAVAILABLE",
            bits?Source::measured_backbuffer:Source::unavailable},
        {"MAX TEXTURE SIZE","UNLIMITED",Source::requested_quality},
        {"FORCE 16-BIT TEXTURES","OFF",Source::requested_quality},
        {"LIGHTING SCOPE","EVERYTHING",Source::requested_quality},
        {"ENVIRONMENT MAPS","ON",Source::requested_quality},
        {"SHADOWS","HIGH RES",Source::requested_quality}
    }};
}
// A single page in the centered 4:3 canvas. All labels share a left
// anchor, all values a right anchor. No per-glyph conditional scaling.
// Native widget integration will use these positions; no renderer here.
struct Layout {
    int left=0,right=0,back_x=0,back_y=0;
    std::array<int,7> row_y{};
};
inline Layout layout(int w,int h) {
    const auto canvas=graphics::fit_4_3(w,h);
    Layout out;
    out.left=canvas.x+canvas.w/10;
    out.right=canvas.x+canvas.w*9/10;
    out.back_x=canvas.x+canvas.w/2;
    for(unsigned i=0;i<out.row_y.size();++i)
        out.row_y[i]=canvas.y+canvas.h*(24+8*int(i))/100;
    out.back_y=canvas.y+canvas.h*80/100;
    return out;
}
// Intended informational-page action policy, not native input interception.
enum class Action {none,back};
enum class Input {cancel,confirm,left,right,up,down,defaults,custom_setup};
constexpr Action action(Input input) noexcept {
    return input==Input::cancel||input==Input::confirm?Action::back:Action::none;
}
}
