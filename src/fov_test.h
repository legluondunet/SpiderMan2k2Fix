#pragma once
#include "movie_fix.h"
#include "graphics_settings.h"
#include <cstdint>
#include <cstring>

namespace fov_test {
// Exact US 1.3 perspective preparation at VA 0x802eb8. Original:
// ST0=height, ST1=width; multiply by horizontal degrees, divide by width,
// convert degrees to radians. The real aspect argument is already stored.
// Preserve the x87 stack depth and the existing relocation at 0x802ec0.
// New vertical angle = original horizontal angle * 3/4 * pi/180.
inline constexpr std::size_t at=0x402eb8, constant_at=0x402ed0;
inline constexpr std::array<unsigned char,12> original{
    0xd8,0x4c,0x24,0x14,0xd8,0xf1,0xd8,0x0d,0x78,0x66,0x89,0x00
};
inline constexpr std::array<unsigned char,12> replacement{
    0xdd,0xd8,0xd9,0x44,0x24,0x14,0xd8,0x0d,0xd0,0x2e,0x80,0x00
};
inline constexpr std::array<unsigned char,4> reference_scale{0x50,0x77,0x56,0x3c};
// The perspective builder at VA 0x83dab3 writes M00=cot(v/2)/aspect
// into the current camera's projection matrix at camera+0x60. Both
// native visibility stages originally used the unexpanded angle instead.
// Recover the actual horizontal half-angle with atan2(1,M00); retain
// the native height/width term, sphere radius and eight-corner tests.
// Near/far, flags, transforms and orthographic bypass remain untouched.
// Both thunks consume the original angle, preserve registers, ESP and
// x87 depth, and write exactly the original cosine/sine stack slots.
// Relative branches only; no relocation entries are added or moved.
struct VisibilitySite {
    std::size_t at,cave;
    std::array<unsigned char,14> original,branch;
    std::array<unsigned char,24> thunk;
};
inline constexpr std::array<VisibilitySite,2> visibility_sites{{
    {0x40536c,0x405c00,
     {0xd9,0xc0,0xd9,0xff,0xd9,0x5c,0x24,0x10,0xd9,0xfe,0xd9,0x5c,0x24,0x20},
     {0xe9,0x8f,0x08,0,0,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90},
     {0xdd,0xd8,0xd9,0xe8,0xd9,0x41,0x60,0xd9,0xf3,0xd9,0xfb,
      0xd9,0x5c,0x24,0x10,0xd9,0x5c,0x24,0x20,0xe9,0x62,0xf7,0xff,0xff}},
    {0x4054f5,0x405c20,
     {0xd9,0xc0,0xd9,0xff,0xd9,0x5c,0x24,0x1c,0xd9,0xfe,0xd9,0x5c,0x24,0x18},
     {0xe9,0x26,0x07,0,0,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90},
     {0xdd,0xd8,0xd9,0xe8,0xd9,0x47,0x60,0xd9,0xf3,0xd9,0xfb,
      0xd9,0x5c,0x24,0x1c,0xd9,0x5c,0x24,0x18,0xe9,0xcb,0xf8,0xff,0xff}}
}};
// Guard both sites and both caves before publishing either change.
// Called only for a verified private image with the widened projection.
inline void apply_visibility(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(replacement.begin(),replacement.end(),b.begin()+at)||
       !std::equal(reference_scale.begin(),reference_scale.end(),b.begin()+constant_at))
        throw std::runtime_error("US 1.3 visibility patch requires widened projection");
    for(const auto& site:visibility_sites)
        if(!std::equal(site.original.begin(),site.original.end(),b.begin()+site.at)||
           !std::all_of(b.begin()+site.cave,b.begin()+site.cave+site.thunk.size(),
                        [](unsigned char v){return v==0xcc;}))
            throw std::runtime_error("US 1.3 visibility patch layout mismatch");
    for(const auto& site:visibility_sites) {
        std::copy(site.branch.begin(),site.branch.end(),b.begin()+site.at);
        std::copy(site.thunk.begin(),site.thunk.end(),b.begin()+site.cave);
    }
}
// Separate world entity list construction: VA 0x634c50, called
// via 0x404408 from 0x62792a. After native entity flag/type checks,
// the call at 0x634e19 goes via 0x40569b to 0x7c84a0, testing a
// four-float sphere against a vector of 16-byte planes. Guard this
// native rejection site when applying the lateral angle correction;
// the call and rejection branch must remain intact.
inline constexpr std::size_t entity_plane_site=0x234e19;
inline constexpr std::array<unsigned char,19> entity_plane_original{
    0xe8,0x7d,0x08,0xdd,0xff,0x84,0xc0,0x0f,0x84,0xd9,0x02,0x00,0x00,
    0x8b,0x54,0x24,0x14,0x8b,0x8a
};
static_assert(entity_plane_site+13+0x2d9==0x2350ff);
// World-space entity planes are built at VA 0x593330, independently
// of the NGL projection. At 0x59349f ST0 is native horizontal half-angle
// (base angle * camera zoom / 2). The projection patch uses vertical
// angle = native horizontal angle * 0.75. Recompute the lateral plane
// half-angle as atan(tan(ST0 * 0.75) * width/height). The subsequent
// native cos/sin and mirrored normal construction are preserved.
// Keep the special projection path selected by [*[0x9441c8]+8] native.
// Only relative branches and a call/pop image-relative data reference;
// original relocation entries, x87 depth, GPRs and flags are preserved.
inline constexpr std::size_t entity_angle_site=0x19349f,entity_angle_cave=0x405c40;
inline constexpr std::array<unsigned char,12> entity_angle_original{
    0xd9,0xc0,0xd9,0xff,0xc7,0x44,0x24,0x20,0,0,0,0
};
inline constexpr std::array<unsigned char,12> entity_angle_branch{
    0xe9,0x9c,0x27,0x27,0,0x90,0x90,0x90,0x90,0x90,0x90,0x90
};
inline constexpr std::size_t entity_angle_ratio_at=37;
inline constexpr std::array<unsigned char,71> entity_angle_template{
    0x9c,0x50,0xe8,0,0,0,0,0x58,0x8b,0x80,0x81,0xe5,0x13,0,
    0x80,0x78,0x08,0,0x75,0x20,
    0x68,0,0,0x40,0x3f,0xd8,0x0c,0x24,0x8d,0x64,0x24,0x04,
    0xd9,0xf2,0xd9,0xc9,0x68,0x39,0x8e,0xe3,0x3f,
    0xd8,0x0c,0x24,0x8d,0x64,0x24,0x04,0xd9,0xc9,0xd9,0xf3,
    0x58,0x9d,0xd9,0xc0,0xd9,0xff,0xc7,0x44,0x24,0x20,0,0,0,0,
    0xe9,0x24,0xd8,0xd8,0xff
};
static_assert(visibility_sites[0].cave+visibility_sites[0].thunk.size()<=visibility_sites[1].cave);
static_assert(visibility_sites[1].cave+visibility_sites[1].thunk.size()<=entity_angle_cave);
inline std::array<unsigned char,71> entity_angle_thunk(unsigned w,unsigned h) {
    if(!graphics::standard_canvas(w,h)||h==0||3ull*w<=4ull*h)
        throw std::runtime_error("US 1.3 entity angle requires supported widescreen");
    const float ratio=float(w)/float(h);
    std::uint32_t bits=0;
    static_assert(sizeof(ratio)==sizeof(bits));
    std::memcpy(&bits,&ratio,sizeof(bits));
    auto thunk=entity_angle_template;
    for(unsigned i=0;i<4;++i)
        thunk[entity_angle_ratio_at+i]=static_cast<unsigned char>(bits>>(i*8));
    return thunk;
}
inline void apply_entity_angle(std::vector<unsigned char>& b,unsigned w,unsigned h) {
    const auto thunk=entity_angle_thunk(w,h);
    if(b.size()!=movie_fix::image_size||
       !std::equal(replacement.begin(),replacement.end(),b.begin()+at)||
       !std::equal(reference_scale.begin(),reference_scale.end(),b.begin()+constant_at)||
       !std::equal(entity_angle_original.begin(),entity_angle_original.end(),
                   b.begin()+entity_angle_site)||
       !std::equal(entity_plane_original.begin(),entity_plane_original.end(),
                   b.begin()+entity_plane_site)||
       !std::all_of(b.begin()+entity_angle_cave,b.begin()+entity_angle_cave+thunk.size(),
                   [](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 entity angle patch layout mismatch");
    std::copy(thunk.begin(),thunk.end(),b.begin()+entity_angle_cave);
    std::copy(entity_angle_branch.begin(),entity_angle_branch.end(),b.begin()+entity_angle_site);
}
inline constexpr bool eligible(int w,int h,graphics::Aspect aspect) {
    // Limit this first trial to ordinary widescreen and the current HD
    // resolution range; visibility correction shares this eligibility.
    return aspect==graphics::Aspect::automatic && w>=640&&h>=480&&
           graphics::standard_canvas(unsigned(w),unsigned(h))&&3*w>4*h;
}
inline void apply(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(original.begin(),original.end(),b.begin()+at)||
       !std::all_of(b.begin()+constant_at,b.begin()+constant_at+4,
                    [](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 projection trial layout mismatch");
    std::copy(reference_scale.begin(),reference_scale.end(),b.begin()+constant_at);
    std::copy(replacement.begin(),replacement.end(),b.begin()+at);
}
}
