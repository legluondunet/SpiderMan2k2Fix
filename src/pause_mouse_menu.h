#pragma once
#include <array>
#include <algorithm>
#include <cstddef>
#include <vector>
#include <string_view>
#include "script_observation.h"

namespace pause_mouse_menu {
// All offsets are relative to the uniquely authenticated pause_menu::position_buttons.
// The two reference variants have the same function layout and edit operands.
struct Span {std::size_t offset,length;const char* sha;const char* origin_z_sha;};
inline constexpr std::array<Span,4> spans{{
    {0,3460,script_observation::signatures[0].sha,script_observation::origin_z_functions[0].sha},
    {5126,188,"4fe947ddf97964bebf6ae84c069286342f691178adad729c5289a38979b7dcc7","f75bde727e4f0b13742b5bd1168666e5c0603d2cab1c6b96dbd4a0424da846f6"},
    {6008,1102,"36ee3deff9165930b7986f0d08f0ef2fa95c23ec857a436106b7c2efd9d60415","36ee3deff9165930b7986f0d08f0ef2fa95c23ec857a436106b7c2efd9d60415"},
    {9630,474,script_observation::signatures[4].sha,script_observation::origin_z_functions[4].sha}
}};
struct Edit {std::size_t fn,offset,length;std::array<unsigned char,6> original,patched;};
// Preserve allocated widgets and teardown. Skip both mouse show calls and
// the mouse-only focus/selection branches. Compact the native index to 0..1;
// both camera widgets and their pulse anchors use the same new row positions.
inline constexpr std::array<Edit,13> edits{{
    {0,1172,6,{1,0x1d,0x80,0x3f,0,0},{1,0x1d,0x00,0x40,0,0}},
    {0,1220,6,{1,0x1d,0x00,0x40,0,0},{1,0x1d,0x40,0x40,0,0}},
    {0,1364,6,{1,0x1d,0xe0,0x40,0,0},{1,0x1d,0xa0,0x40,0,0}},
    {0,1412,6,{1,0x1d,0x00,0x41,0,0},{1,0x1d,0xc0,0x40,0,0}},
    {1,44,4,{6,0x1d,0xfc,0xff},{5,3,24,0}}, // +44 -> +72
    {2,180,4,{6,0x1d,0xfc,0xff},{5,3,136,0}}, // +180 -> +320
    {2,328,6,{1,0x0b,0x00,0x40,0,0},{1,0x0b,0x80,0x3f,0,0}},
    {3,136,6,{1,0x0d,0x00,0x40,0,0},{1,0x0d,0x80,0x3f,0,0}},
    {3,182,6,{1,0x1d,0x00,0x40,0,0},{1,0x1d,0x80,0x3f,0,0}},
    {3,260,6,{1,0x1d,0x80,0x3f,0,0},{1,0x1d,0x00,0x40,0,0}},
    {3,288,4,{6,0x1d,0xf8,0xff},{5,3,88,0}}, // +288 -> +380
    {3,388,6,{1,0x0b,0x00,0x40,0,0},{1,0x0b,0x80,0x3f,0,0}},
    {3,444,6,{1,0x1d,0xe0,0x40,0,0},{1,0x1d,0xa0,0x40,0,0}}
}};
template<class Hash>
bool prepare(const std::vector<unsigned char>& input,const script_observation::Result& matches,
             std::vector<unsigned char>& candidate,Hash hash) {
    if(matches[0].count!=1||matches[4].count!=1)return false;
    const auto base=matches[0].offset;
    if(base>input.size()||spans.back().offset+spans.back().length>input.size()-base||
        matches[4].offset!=base+spans.back().offset)return false;
    for(const auto& span:spans) {
        const auto digest=hash(input.data()+base+span.offset,span.length);
        if(digest!=span.sha&&digest!=span.origin_z_sha)return false;
    }
    for(const auto& e:edits) {
        const auto at=base+spans[e.fn].offset+e.offset;
        if(!std::equal(e.original.begin(),e.original.begin()+e.length,input.data()+at))return false;
    }
    candidate=input;
    for(const auto& e:edits)
        std::copy_n(e.patched.begin(),e.length,candidate.data()+base+spans[e.fn].offset+e.offset);
    return true;
}
}
