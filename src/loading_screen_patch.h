#pragma once
#include "pause_typography_patch.h"
#include "movie_present_patch.h"
namespace loading_screen_patch {
// Exact US 1.3 loading-screen experiment; only on the already verified
// derived typography image. The final loading refresh still executes once.
inline constexpr std::size_t final_at=0x1c3810,final_cave=0x1c3850;
inline constexpr std::size_t present_at=0x4025ae,present_cave=0x402800;
inline constexpr std::array<unsigned char,5> final_original{0xe8,0xa8,0x0b,0xe4,0xff};
inline constexpr std::array<unsigned char,14> present_original{
    0x6a,0,0x6a,0,0x6a,0,0x8b,0x10,0x6a,0,0x50,0xff,0x52,0x3c};
inline constexpr std::array<unsigned char,17> final_bridge{
    0x51,0xe8,0,0,0,0,0x58,0xff,0x90,0,0,0,0,0x83,0xc4,0x04,0xc3};
inline constexpr std::array<unsigned char,38> present_bridge{
    0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,
    0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,
    0xe8,0,0,0,0,0x58,0xff,0x90,0,0,0,0,0x83,0xc4,0x14,0xc2,0x14,0};
inline void apply(std::vector<unsigned char>& b) {
    using namespace movie_scale_patch;
    const auto empty=[&](std::size_t at,std::size_t n,unsigned char v) {
        return std::all_of(b.begin()+at,b.begin()+at+n,[=](unsigned char x){return x==v;});
    };
    if(b.size()!=movie_fix::image_size||get32(b,0x1a8)!=extra_rva||
       get32(b,0x2a0)!=0x2400||get32(b,extra+240)!=extra_rva+0x200||
       get32(b,extra+252)!=extra_rva+0x1d8||
       get32(b,extra+256)!=extra_rva+0x120||
       get32(b,extra+0x130)!=extra_rva+0x218||
       get32(b,0x204)!=extra_rva+0x138-0x14a9734||
       !empty(extra+0x134,12,0)||!empty(extra+0x300,0xc0,0)||
       !std::equal(final_original.begin(),final_original.end(),b.begin()+final_at)||
       !std::equal(present_original.begin(),present_original.end(),b.begin()+present_at)||
       !movie_present_patch::matches(b)||
       !empty(final_cave,final_bridge.size(),0xcc)||!empty(present_cave,present_bridge.size(),0xcc))
        throw std::runtime_error("US 1.3 loading screen trial layout mismatch");
    for(unsigned i=0;i<5;++i)
        if(get32(b,extra+0x200+4*i)!=get32(b,extra+0x120+4*i))
            throw std::runtime_error("US 1.3 loading trial import mismatch");
    // All five existing IAT entries remain intact. New names and relocated
    // lookup table fit in the already mapped .idata tail; preserve audio flag.
    put32(b,extra+240,extra_rva+0x300);
    put32(b,extra+0x134,extra_rva+0x320);
    put32(b,extra+0x138,extra_rva+0x360);
    for(unsigned i=0;i<7;++i)put32(b,extra+0x300+4*i,get32(b,extra+0x120+4*i));
    constexpr char final_name[]="SpiderMan2k2FixLoadingFinal",present_name[]="SpiderMan2k2FixLoadingPresent";
    std::memcpy(b.data()+extra+0x322,final_name,sizeof(final_name));
    std::memcpy(b.data()+extra+0x362,present_name,sizeof(present_name));
    put32(b,0x204,extra_rva+0x140-0x14a9734);
    std::copy(final_bridge.begin(),final_bridge.end(),b.begin()+final_cave);
    put32(b,final_cave+9,extra_rva+0x134-static_cast<std::uint32_t>(final_cave+6));
    b[final_at]=0xe8;put32(b,final_at+1,static_cast<std::uint32_t>(final_cave-final_at-5));
    std::copy(present_bridge.begin(),present_bridge.end(),b.begin()+present_cave);
    put32(b,present_cave+28,extra_rva+0x138-static_cast<std::uint32_t>(present_cave+25));
    constexpr std::array<unsigned char,9> arguments{0x6a,0,0x6a,0,0x6a,0,0x6a,0,0x50};
    std::copy(arguments.begin(),arguments.end(),b.begin()+present_at);
    b[present_at+9]=0xe8;
    put32(b,present_at+10,static_cast<std::uint32_t>(present_cave-present_at-14));
    if(!movie_present_patch::apply(b,present_cave))
        throw std::runtime_error("US 1.3 movie Present layout mismatch");
}
}
