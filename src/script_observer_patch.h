#pragma once
#include "ui_quad_patch.h"
namespace script_observer_patch {
// Only the verified SXL load call in the US 1.3 SX loader. The bridge
// converts its thiscall ABI into a cdecl export; the original native
// loader remains responsible for allocation, ownership and return value.
inline constexpr std::size_t call_at=0x3e0927,cave=0x3e0c90;
inline constexpr std::array<unsigned char,5> original{0xe8,0x13,0xbd,0xc2,0xff};
inline constexpr std::array<unsigned char,5> branch{0xe8,0x64,0x03,0,0};
inline constexpr std::array<unsigned char,27> thunk{
    0xff,0x74,0x24,0x08,0xff,0x74,0x24,0x08,0x51,
    0xe8,0,0,0,0,0x58,0xff,0x90,0xce,0xa4,0x0c,0x01,
    0x83,0xc4,0x0c,0xc2,0x08,0
};
inline void apply(std::vector<unsigned char>& b) {
    using namespace movie_scale_patch;
    if(b.size()!=movie_fix::image_size||get32(b,0x1a8)!=extra_rva||
       get32(b,extra+240)!=extra_rva+0x170||
       get32(b,extra+252)!=extra_rva+0x130||
       get32(b,extra+0x120)!=extra_rva+0x140||
       get32(b,extra+0x124)!=extra_rva+0x180||
       get32(b,extra+0x128)!=extra_rva+0x1a0||
       get32(b,extra+0x12c)!=0||
       std::memcmp(b.data()+extra+0x130,"fix.dll",8)!=0||
       b[extra+0x1c0]!=0||
       !std::all_of(b.begin()+extra+0x1c4,b.begin()+extra+0x200,[](unsigned char v){return v==0;})||
       !std::equal(original.begin(),original.end(),b.begin()+call_at)||
       !std::all_of(b.begin()+cave,b.begin()+cave+thunk.size(),[](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 script observer layout mismatch");
    // Relocate the lookup table and DLL name to leave space for the
    // additional IAT slot and terminator. Existing three IAT slots stay put.
    put32(b,extra+240,extra_rva+0x1c4);
    put32(b,extra+252,extra_rva+0x1d8);
    put32(b,extra+0x12c,extra_rva+0x1e0);
    put32(b,extra+0x130,0);
    std::fill_n(b.begin()+extra+0x134,4,static_cast<unsigned char>(0));
    put32(b,extra+0x1c4,extra_rva+0x140);
    put32(b,extra+0x1c8,extra_rva+0x180);
    put32(b,extra+0x1cc,extra_rva+0x1a0);
    put32(b,extra+0x1d0,extra_rva+0x1e0);
    put32(b,extra+0x1d4,0);
    constexpr char dll[]="fix.dll",name[]="SpiderMan2k2FixObserveScript";
    static_assert(sizeof(name)+2<=0x20);
    std::memcpy(b.data()+extra+0x1d8,dll,sizeof(dll));
    std::memcpy(b.data()+extra+0x1e2,name,sizeof(name));
    put32(b,0x204,extra_rva+0x134-0x14a9734);
    std::copy(branch.begin(),branch.end(),b.begin()+call_at);
    std::copy(thunk.begin(),thunk.end(),b.begin()+cave);
}
}
