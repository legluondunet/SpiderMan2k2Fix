#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

// US 1.3 experiment, offline on a private launch copy only.
// Call site 0x80c15b (via thunk 0x404020) supplies the movie object in ESI.
// ESI+0x44 and +0x48 are the backbuffer width and height cached at movie open.
// The padded texture was allocated from those same dimensions.
// Preserve the relocated absolute device operand at its original offset.
namespace movie_fix {
// Native Windows video already worked in the original game. Enable the
// validated correction automatically on Wine; native validation remains pending.
enum class Policy { automatic, disabled, forced };
// HD needs the bounded movie routine as its verified intermediate image,
// including on native Windows. An explicit disabled policy stays disabled.
inline constexpr bool enabled(Policy policy,bool wine,bool hd=false) {
    return policy==Policy::forced || (policy==Policy::automatic && (wine || hd));
}
inline constexpr const char* policy_name(Policy policy) {
    return policy==Policy::automatic?"auto":policy==Policy::disabled?"disabled":"forced";
}
inline constexpr std::size_t offset=0x3fa710, image_size=5652480;
inline constexpr char output_sha[]="30dca11f8613cc59aa926f601ef4335b46dd7cb2e69a077753a152055b12a081";
inline constexpr std::array<unsigned char,48> original{
    0x8b,0x54,0x24,0x08,0xa1,0x18,0x7a,0xb7,0x00,0x6a,0x00,0x52,0x8b,0x54,0x24,0x0c,
    0x8b,0x08,0x6a,0x00,0x6a,0x00,0x52,0x50,0xff,0x51,0x70,0xc3,0x90,0x90,0x90,0x90,
    0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc
};
inline constexpr std::array<unsigned char,48> replacement{
    0x8b,0x54,0x24,0x08,0xa1,0x18,0x7a,0xb7,0x00, // dst, device
    0xff,0x76,0x48,0xff,0x76,0x44,0x6a,0x00,0x6a,0x00, // RECT(0,0,width,height)
    0x8b,0xcc,0x6a,0x00,0x52,0x6a,0x01,0x51,0xff,0x74,0x24,0x24,0x50,
    0x8b,0x08,0xff,0x51,0x70, // CopyRects(src,&rect,1,dst,null)
    0x83,0xc4,0x10,0xc3, // free RECT; preserve caller's cdecl stack
    0x90,0x90,0x90,0x90,0x90,0x90,0x90
};
// The launcher MUST also verify the entire input and output SHA-256.
inline void apply(std::vector<unsigned char>& image) {
    if(image.size()!=image_size ||
       !std::equal(original.begin(),original.end(),image.begin()+offset))
        throw std::runtime_error("US 1.3 movie patch input mismatch");
    std::copy(replacement.begin(),replacement.end(),image.begin()+offset);
}
}
