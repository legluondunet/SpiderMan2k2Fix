#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "movie_fix.h"
namespace hd_test {
// Exact US 1.3 windowed-only presentation dimensions. Do not edit the
// fullscreen mode selection or the window's native creation parameters.
inline constexpr std::size_t width_at=0x3f8422,height_at=0x3f8446;
inline constexpr std::array<unsigned char,7> width_old{0xb8,0x80,0x02,0,0,0xeb,0x12};
inline constexpr std::array<unsigned char,7> height_old{0xb8,0xe0,0x01,0,0,0xeb,0x13};
struct Size {unsigned width,height;};
inline bool supported(Size s) {
    // First experiment deliberately stays within a 2048x2048 padded Bink
    // surface, and never shrinks the reference 640x480 backbuffer.
    return s.width>=640 && s.height>=480 && s.width<=2048 && s.height<=2048;
}
inline void apply(std::vector<unsigned char>& image,Size s) {
    if(!supported(s))throw std::runtime_error("HD test dimensions outside 640x480..2048x2048");
    if(image.size()!=movie_fix::image_size ||
       !std::equal(width_old.begin(),width_old.end(),image.begin()+width_at) ||
       !std::equal(height_old.begin(),height_old.end(),image.begin()+height_at))
        throw std::runtime_error("US 1.3 windowed resolution patch mismatch");
    for(unsigned i=0;i<4;++i) {
        image[width_at+1+i]=static_cast<unsigned char>(s.width>>(8*i));
        image[height_at+1+i]=static_cast<unsigned char>(s.height>>(8*i));
    }
}
}
