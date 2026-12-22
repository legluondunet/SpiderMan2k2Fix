#pragma once
#include "movie_fix.h"
namespace screenshot_patch {
// Native screenshot action 0x11b calls VA 0x407eaa -> 0x7fd170,
// the Shot%04u.bmp backbuffer capture. Replace only this call in
// profiles with the in-process F9 Present hook.
inline constexpr std::size_t site=0x1c54c0;
inline constexpr std::array<unsigned char,30> original{
    0x68,0x1b,0x01,0,0,0x8b,0xcb,0xe8,0xa5,0x4e,0xe4,0xff,
    0xd8,0x1d,0x24,0xff,0x89,0,0xdf,0xe0,0xf6,0xc4,0x44,
    0x7a,0x05,0xe8,0xcc,0x29,0xe4,0xff
};
inline void apply(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(original.begin(),original.end(),b.begin()+site))
        throw std::runtime_error("US 1.3 screenshot call layout mismatch");
    std::fill_n(b.begin()+site+25,5,static_cast<unsigned char>(0x90));
}
}
