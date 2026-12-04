#pragma once
#include "script_observer_patch.h"
namespace pause_typography_patch {
// Exact US 1.3 float-push handler. Preserve the native VM stack update.
// Filter the three original float bit patterns before calling the DLL.
// The bridge preserves EFLAGS, all integer registers and x87/SSE state.
// No new relocations; relative branches and a call/pop IAT reference.
inline constexpr std::size_t at=0x3e823c,cave=0x3e0cc0;
inline constexpr std::array<unsigned char,7> original{0xd9,0x44,0x24,0x14,0x8b,0x55,0x14};
inline constexpr std::array<unsigned char,7> branch{0xe9,0x7f,0x8a,0xff,0xff,0x90,0x90};
inline constexpr std::array<unsigned char,106> thunk{
    0x9c,0x81,0x7c,0x24,0x18,0x9a,0x99,0x99,0x3f,0x74,0x21,
    0x81,0x7c,0x24,0x18,0,0,0,0x40,0x74,0x17,
    0x81,0x7c,0x24,0x18,0xcd,0xcc,0x0c,0x40,0x74,0x0d,
    0x9d,0xd9,0x44,0x24,0x14,0x8b,0x55,0x14,0xe9,0x57,0x75,0,0,
    0x60,0x89,0xe3,0x81,0xec,0x10,0x02,0,0,0x83,0xe4,0xf0,
    0x0f,0xae,0x04,0x24,0xdb,0xe3,0xff,0x73,0x38,0xff,0x73,0x4c,
    0xe8,0,0,0,0,0x58,0xff,0x90,0x67,0xa4,0x0c,0x01,
    0x83,0xc4,0x08,0x0f,0xae,0x0c,0x24,0x89,0xdc,0x50,0xd9,0x04,0x24,
    0x83,0xc4,0x04,0x61,0x9d,0x8b,0x55,0x14,0xe9,0x19,0x75,0,0
};
inline void apply(std::vector<unsigned char>& b) {
    using namespace movie_scale_patch;
    if(b.size()!=movie_fix::image_size||get32(b,0x1a8)!=extra_rva||
       get32(b,0x2a0)!=0x2400||get32(b,extra+240)!=extra_rva+0x1c4||
       get32(b,extra+252)!=extra_rva+0x1d8||
       get32(b,extra+0x120)!=extra_rva+0x140||
       get32(b,extra+0x124)!=extra_rva+0x180||
       get32(b,extra+0x128)!=extra_rva+0x1a0||
       get32(b,extra+0x12c)!=extra_rva+0x1e0||
       get32(b,extra+0x130)!=0||get32(b,extra+0x134)!=0||
       !std::all_of(b.begin()+extra+0x200,b.begin()+extra+0x240,[](unsigned char v){return v==0;})||
       !std::equal(original.begin(),original.end(),b.begin()+at)||
       !std::all_of(b.begin()+cave,b.begin()+cave+thunk.size(),[](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 typography VM layout mismatch");
    // All four previously imported functions retain their exact IAT slots.
    // The existing audio trial already mapped the required .idata space;
    // new lookup table/name are below its independent flag at raw 0x509300.
    put32(b,extra+240,extra_rva+0x200);
    put32(b,extra+0x130,extra_rva+0x218);
    put32(b,extra+0x134,0);
    for(unsigned i=0;i<5;++i)put32(b,extra+0x200+4*i,get32(b,extra+0x120+4*i));
    put32(b,extra+0x214,0);
    constexpr char name[]="SpiderMan2k2FixPauseLiteral";
    static_assert(0x21a+sizeof(name)<=0x240);
    std::memcpy(b.data()+extra+0x21a,name,sizeof(name));
    put32(b,0x204,extra_rva+0x138-0x14a9734);
    std::copy(branch.begin(),branch.end(),b.begin()+at);
    std::copy(thunk.begin(),thunk.end(),b.begin()+cave);
}
}
