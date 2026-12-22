#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace movie_present_patch {
// The Bink decoder calls the 0x403170 thunk after drawing each frame.
// Its target 0x801df0 presents directly, unlike the usual 0x802590
// refresh. Both pass the same five arguments and use the same ABI.
inline constexpr std::size_t at=0x401df5;
inline constexpr std::array<unsigned char,14> original{
    0x6a,0,0x6a,0,0x6a,0,0x8b,0x08,0x6a,0,0x50,0xff,0x51,0x3c};
inline constexpr std::array<unsigned char,9> arguments{
    0x6a,0,0x6a,0,0x6a,0,0x6a,0,0x50};
inline bool matches(const std::vector<unsigned char>& b) noexcept {
    return b.size()>=at+original.size()&&std::equal(original.begin(),original.end(),b.begin()+at);
}
inline bool apply(std::vector<unsigned char>& b,std::size_t bridge) noexcept {
    if(!matches(b)||bridge>=b.size())return false;
    std::copy(arguments.begin(),arguments.end(),b.begin()+at);
    b[at+9]=0xe8;
    const auto rel=std::uint32_t(bridge)-std::uint32_t(at+14);
    for(unsigned i=0;i<4;++i)b[at+10+i]=static_cast<unsigned char>(rel>>(8*i));
    return true;
}
}
