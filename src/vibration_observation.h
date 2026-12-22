#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace vibration_observation {
// Original PC US 1.3 scheduler and hardware output entry thunks.
enum class Kind : std::uint8_t { timed,steady,stop,enable,disable,restore,output,device_stop };
struct Site {
    Kind kind;
    std::uint32_t thunk,body;
    unsigned arguments;
    const char* name;
    std::array<std::uint8_t,16> signature;
};
inline constexpr std::array<Site,8> sites{{
    {Kind::timed,0x401d70,0x7c7ba0,6,"timed",{0x53,0x56,0x8b,0xf1,0x8b,0x0d,0xa8,0x73,0x94,0x00,0x57,0x8b,0x41,0x20,0xd1,0xe8}},
    {Kind::steady,0x405b6e,0x7c7890,2,"steady",{0x56,0x8b,0xf1,0x8b,0x0d,0xa8,0x73,0x94,0x00,0x8b,0x41,0x20,0xd1,0xe8,0xf6,0xd0}},
    {Kind::stop,0x407bcb,0x7c73f0,0,"stop",{0x8a,0x51,0x58,0x33,0xc0,0x3a,0xd0,0x74,0x44,0xba,0x00,0x00,0x80,0xbf,0x88,0x41}},
    {Kind::enable,0x406c9e,0x7c7340,0,"enable",{0xa1,0x90,0x06,0x92,0x00,0x8b,0x88,0x1c,0x01,0x00,0x00,0x8b,0x81,0xdc,0x14,0x00}},
    {Kind::disable,0x40eeee,0x7c7370,0,"disable",{0x8a,0x51,0x58,0x33,0xc0,0x3a,0xd0,0x74,0x44,0xba,0x00,0x00,0x80,0xbf,0x88,0x41}},
    {Kind::restore,0x40a83f,0x7c79c0,9,"restore",{0x53,0x56,0x8b,0xf1,0x8b,0x0d,0xa8,0x73,0x94,0x00,0x8b,0x41,0x20,0xd1,0xe8,0xf6}},
    {Kind::output,0x4027e8,0x821620,1,"output",{0x83,0xec,0x5c,0x55,0x8b,0xe9,0x8b,0x45,0x00,0xff,0x50,0x44,0x84,0xc0,0x0f,0x84}},
    {Kind::device_stop,0x4065c8,0x8217b0,0,"device_stop",{0x56,0x8b,0xf1,0x8b,0x06,0xff,0x50,0x44,0x84,0xc0,0x74,0x0c,0x8b,0x86,0x98,0x02}}
}};
// The timed entry is also needed to identify the native menu's preview.
inline constexpr unsigned transport_mask=(1u<<static_cast<unsigned>(Kind::timed))|
    (1u<<static_cast<unsigned>(Kind::output))|(1u<<static_cast<unsigned>(Kind::device_stop));
inline bool menu_preview(const std::array<std::uint32_t,10>& words) noexcept {
    // Verified two-argument script handler return PC; exact original
    // controller_setup preview operands: 1.0, 0.25, 0, 0, 1, 0.
    return words[0]==0x520540&&words[1]==0x3f800000&&words[2]==0x3e800000&&
        words[3]==0&&words[4]==0&&words[5]==1&&words[6]==0;
}
inline void put(std::uint8_t* p,std::uint32_t word) noexcept {
    for(unsigned i=0;i<4;++i)p[i]=static_cast<std::uint8_t>(word>>(8*i));
}
using Jump=std::array<std::uint8_t,5>;
inline Jump jump(std::uint32_t from,std::uint32_t to) noexcept {
    Jump code{0xe9};put(code.data()+1,to-(from+5));return code;
}
struct SiteCheck {
    Jump original{};
    std::array<std::uint8_t,16> body{};
    bool thunk_read=false,body_read=false,thunk_match=false,body_match=false;
    bool valid() const noexcept {return thunk_match&&body_match;}
};
template<class Read> SiteCheck inspect(const Site& site,Read read) noexcept {
    SiteCheck check{};
    check.thunk_read=read(site.thunk,check.original.data(),check.original.size());
    check.body_read=read(site.body,check.body.data(),check.body.size());
    check.thunk_match=check.thunk_read&&check.original==jump(site.thunk,site.body);
    check.body_match=check.body_read&&check.body==site.signature;
    return check;
}
template<class Read> unsigned guard_mask(std::uint32_t base,Read read) noexcept {
    if(base!=0x400000)return 0;
    unsigned mask=0;
    for(unsigned i=0;i<sites.size();++i)
        if(inspect(sites[i],read).valid())mask|=1u<<i;
    return mask;
}
template<class Read> bool guarded(std::uint32_t base,Read read) noexcept {
    return guard_mask(base,read)==(1u<<sites.size())-1u;
}
// Preserve all integer registers, EFLAGS and x87/SSE. The original
// return address and arguments remain at saved ESP+36. Tail-jump to the
// native body (the original callee still owns stack cleanup).
using Stub=std::array<std::uint8_t,57>;
inline Stub stub(std::uint32_t at,std::uint32_t helper,const Site& site) noexcept {
    Stub code{
        0x9c,0x60,0x8b,0xec,                       // pushfd; pushad; mov ebp,esp
        0x81,0xec,0x10,0x02,0,0,0x83,0xe4,0xf0,  // aligned fx area
        0x0f,0xae,0x04,0x24,0xdb,0xe3,0xfc,      // fxsave; fninit; cld
        0x83,0xec,0x04,                          // align cdecl call
        0x8d,0x45,0x24,0x50,                     // original frame (&return)
        0xff,0x75,0x18,                          // saved ECX (this)
        0x6a,static_cast<std::uint8_t>(site.kind),  // kind
        0xb8,0,0,0,0,0xff,0xd0,                  // mov eax,helper; call eax
        0x83,0xc4,0x10,0x0f,0xae,0x0c,0x24,      // unwind; fxrstor
        0x8b,0xe5,0x61,0x9d,                     // restore
        0xe9,0,0,0,0,0x90,0x90                   // original native body; padding
    };
    put(code.data()+33,helper);
    put(code.data()+51,site.body-(at+55));
    return code;
}
inline float as_float(std::uint32_t value) noexcept {
    float out=0;std::memcpy(&out,&value,4);return out;
}
} // namespace vibration_observation

