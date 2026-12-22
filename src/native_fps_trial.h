#pragma once
#include "movie_fix.h"
#include <cstdint>
#include <cstring>
#include <limits>

namespace native_fps_trial {
// US 1.3 native outer-loop wait: timeGetTime elapsed seconds are
// compared to the minimum frame duration. Do not change FRAME_LOCK,
// which instead overrides the engine's simulation delta.
inline constexpr size_t loop_at=0x42ee47, threshold_at=0x4a9fc0;
inline constexpr std::array<unsigned char,56> loop{
    0x8d,0x4c,0x24,0x14,0xe8,0x06,0xb2,0xbd,0xff,
    0x8b,0xce,0xe8,0xe9,0x90,0xbd,0xff,
    0x8d,0x4c,0x24,0x14,0xe8,0x56,0xd9,0xbd,0xff,
    0xd8,0x1d,0xc0,0x9f,0x8a,0x00,0xdf,0xe0,0xf6,0xc4,0x05,0x7b,0xea,
    0x8b,0x76,0x18,0x8d,0x4c,0x24,0x14,0xe8,0x3d,0xd9,0xbd,0xff,
    0xd9,0x9e,0xa4,0x02,0x00,0x00
};
inline constexpr std::array<unsigned char,4> original{0x89,0x88,0x08,0x3c};
inline constexpr bool supported(unsigned fps) noexcept {return fps>=30&&fps<=120;}
inline void apply(std::vector<unsigned char>& image,unsigned fps) {
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
    if(!supported(fps))throw std::runtime_error("Native FPS trial requires FPSLimit=30..120");
    if(image.size()!=movie_fix::image_size||
       !std::equal(loop.begin(),loop.end(),image.begin()+loop_at)||
       !std::equal(original.begin(),original.end(),image.begin()+threshold_at))
        throw std::runtime_error("US 1.3 native FPS trial input mismatch");
    const float seconds=1.0f/static_cast<float>(fps);
    uint32_t bits=0;
    std::memcpy(&bits,&seconds,sizeof(bits));
    for(unsigned i=0;i<4;++i)
        image[threshold_at+i]=static_cast<unsigned char>(bits>>(8*i));
}
}
