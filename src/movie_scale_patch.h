#pragma once
#include "movie_fix.h"
#include <cstdint>
#include <cstring>

namespace movie_scale_patch {
// Exact, hash-locked US 1.3 image only. Extend the existing writable
// .idata into its verified zero-filled file padding. Preserve every
// original import and IAT slot; add one ordinary load-time import.
inline constexpr std::size_t old_import=0x507000, extra=0x509040;
inline constexpr std::uint32_t extra_rva=0x14ab040;
inline constexpr std::array<unsigned char,48> stub{
    0x8b,0x54,0x24,0x08,0xa1,0x18,0x7a,0xb7,0x00,
    0x8b,0x4e,0x28,0xff,0x76,0x04,0xff,0x71,0x04,0xff,0x31,
    0x52,0xff,0x74,0x24,0x14,0x50,0xe8,0,0,0,0,0x59,
    0xff,0x91,0x31,0x0a,0x0b,0x01,0x83,0xc4,0x18,0xc3,
    0x90,0x90,0x90,0x90,0x90,0x90
};
inline std::uint32_t get32(const std::vector<unsigned char>& b,std::size_t o) {
    std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(b[o+i])<<(i*8);return v;
}
inline void put32(std::vector<unsigned char>& b,std::size_t o,std::uint32_t v) {
    for(unsigned i=0;i<4;++i)b[o+i]=static_cast<unsigned char>(v>>(8*i));
}
inline void apply(std::vector<unsigned char>& b,bool audio_focus=false) {
    // Caller has already verified the full original and bounded-movie hashes
    // and applied the separately checked HD dimensions. If paired audio
    // focus is enabled, its verified flag at raw 0x509300 requires a larger
    // writable .idata virtual size; the movie import uses [0x509040,0x509240).
    if(b.size()!=movie_fix::image_size || get32(b,0x3c)!=0x128 ||
       get32(b,0x1a8)!=0x14a9000 || get32(b,0x1ac)!=0x104 ||
       get32(b,0x200)!=0x14a9734 || get32(b,0x204)!=0x630 ||
       get32(b,0x2a0)!=(audio_focus?0x2400u:0x2030u) || get32(b,0x2a4)!=0x14a9000 ||
       get32(b,0x2a8)!=0x3000 || get32(b,0x2ac)!=old_import ||
       !std::equal(movie_fix::replacement.begin(),movie_fix::replacement.end(),b.begin()+movie_fix::offset) ||
       !std::all_of(b.begin()+old_import+240,b.begin()+old_import+260,[](unsigned char v){return v==0;}) ||
       !std::all_of(b.begin()+extra,b.begin()+extra+0x200,[](unsigned char v){return v==0;}))
        throw std::runtime_error("US 1.3 movie import layout mismatch");
    std::copy_n(b.begin()+old_import,240,b.begin()+extra);
    put32(b,extra+240,extra_rva+0x128); // lookup table
    put32(b,extra+252,extra_rva+0x130); // DLL name
    put32(b,extra+256,extra_rva+0x120); // IAT
    put32(b,extra+0x120,extra_rva+0x140);
    put32(b,extra+0x128,extra_rva+0x140);
    constexpr char dll[]="fix.dll",name[]="SpiderMan2k2FixDrawMovie";
    std::memcpy(b.data()+extra+0x130,dll,sizeof(dll));
    std::memcpy(b.data()+extra+0x142,name,sizeof(name));
    put32(b,0x1a8,extra_rva);put32(b,0x1ac,280);
    put32(b,0x2a0,audio_focus?0x2400u:0x2200u);
    put32(b,0x204,extra_rva+0x128-0x14a9734);
    // Movie-only call target. Keep the existing relocated device operand.
    // The local call/pop calculates the new import slot relative to image
    // position, so no additional base relocation is required.
    std::copy(stub.begin(),stub.end(),b.begin()+movie_fix::offset);
}
}
