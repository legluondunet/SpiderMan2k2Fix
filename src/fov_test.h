#pragma once
#include "movie_fix.h"
#include "graphics_settings.h"
#include <cstdint>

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
inline constexpr bool eligible(int w,int h,graphics::Aspect aspect) {
    // Limit this first trial to ordinary widescreen and the current HD
    // resolution range; culling has not yet been corrected.
    return aspect==graphics::Aspect::automatic && w>=640&&h>=480&&
           w<=2048&&h<=2048&&3*w>4*h&&9*w<=16*h;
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
